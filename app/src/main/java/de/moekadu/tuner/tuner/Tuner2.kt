package de.moekadu.tuner.tuner

import android.content.Context
import android.net.Uri
import de.moekadu.tuner.instruments.Instrument
import de.moekadu.tuner.misc.DefaultValues
import de.moekadu.tuner.misc.WaveWriter
import de.moekadu.tuner.misc.writeWave
import de.moekadu.tuner.musicalscale.MusicalScale2
import de.moekadu.tuner.notedetection.FrequencyEvaluationResult
import de.moekadu.tuner.notedetection.FrequencyEvaluator
import de.moekadu.tuner.notenames.MusicalNote
import de.moekadu.tuner.pitchfinder.PitchFinder
import de.moekadu.tuner.pitchfinder.PitchFinderResult
import de.moekadu.tuner.preferences.PreferenceResources
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.cancelAndJoin
import kotlinx.coroutines.channels.Channel
import kotlinx.coroutines.channels.getOrElse
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import kotlinx.coroutines.withContext

class Tuner2(
    private val pref: PreferenceResources,
    private var instrument: StateFlow<Instrument>,
    private var musicalScale: StateFlow<MusicalScale2>,
    private val scope: CoroutineScope,
    private val onFrequencyDetected: FrequencyDetectedListener?,
    private val onFrequencyEvaluated: FrequencyEvaluatedListener,
    private val enableWaveWriter: Boolean
) {
    fun interface FrequencyDetectedListener {
        /** Method called when a new frequency is detected.
         * @param result The frequency detection result.
         */
        fun onFrequencyDetected(result: PitchFinderResult)
    }

    fun interface FrequencyEvaluatedListener {
        /** Method called when a detected frequency is postprocessed.
         * This means the resulting frequency is filtered, smoothed and a target note is set.
         * @param result The postprocessing result.
         */
        fun onFrequencyEvaluated(result: FrequencyEvaluationResult)
    }

    private val pitchFinder = PitchFinder()

    /** User defined target note.
     * This should only be touched in the run-coroutine.
     */
    private var userDefinedTargetNote: MusicalNote? = null
    private val userDefinedTargetNoteChannel = Channel<MusicalNote?>(Channel.CONFLATED)

    private val configChangeSignalChannel = Channel<Boolean>(Channel.CONFLATED)
    private val startStopChannel = Channel<Boolean>(Channel.CONFLATED)

    private var job: Job? = null

    private val mutex = Mutex()
    private var storedSamples = floatArrayOf()
    private var storedSampleRate = 0

    init {
        scope.launch(Dispatchers.IO) {
            pref.overlap.collect {
                updatePitchFinderParameters(overlap = it)
                configChangeSignalChannel.trySend(true)
            }
        }
        scope.launch(Dispatchers.IO) {
            pref.windowSize.collect { updatePitchFinderParameters(windowSize = it)}
            configChangeSignalChannel.trySend(true)
        }

        // TODO: delete windowing preference
//        scope.launch {
//            pref.windowing.collect { restartChannel.trySend(Command.ChangePreferences) }
//        }
        scope.launch(Dispatchers.IO) {
            pref.numMovingAverage.collect { configChangeSignalChannel.trySend(true) }
        }
        scope.launch(Dispatchers.IO) {
            pref.toleranceInCents.collect { configChangeSignalChannel.trySend(true) }
        }
        scope.launch(Dispatchers.IO) {
            pref.pitchHistoryNumFaultyValues.collect {  configChangeSignalChannel.trySend(true) }
        }
        scope.launch(Dispatchers.IO) {
            pref.maxNoise.collect {  configChangeSignalChannel.trySend(true) }
        }
        scope.launch(Dispatchers.IO) {
            pref.minHarmonicEnergyContent.collect {  configChangeSignalChannel.trySend(true) }
        }

        if (enableWaveWriter) {
            scope.launch {
                pref.waveWriterDurationInSeconds.collect {
                    pitchFinder.setExtraSamplesBufferDuration(it.toFloat())
                }
            }
            pitchFinder.setExtraSamplesBufferDuration(pref.waveWriterDurationInSeconds.value.toFloat())
        }
        scope.launch(Dispatchers.IO) {
            for (s in startStopChannel) {
                job?.cancel()
                // also stop here to abort blocking calls in the job-coroutine
                pitchFinder.stop()
                job?.join()
                //job?.cancelAndJoin()
                job = null
                val s2 = startStopChannel.tryReceive().getOrNull()
                if (s2 == true || (s2 == null && s))
                    job = scope.launch { run() }
            }
        }
    }

    /** Start the tuner job. */
    fun connect() {
        startStopChannel.trySend(true)
    }

    /** Stop the tuner job. */
    fun disconnect() {
        startStopChannel.trySend(false)
    }

    fun finalize() {
        pitchFinder.finalize()
    }

    private fun updatePitchFinderParameters(
        windowSize: Int? = null,
        overlap: Float? = null,
    ) {
        pitchFinder.updateParameters(
            chunkSize = windowSize ?: pref.windowSize.value,
            overlap = overlap ?: pref.overlap.value,
            frequencyMin = DefaultValues.FREQUENCY_MIN,
            frequencyMax = DefaultValues.FREQUENCY_MAX,
            seqRequiredAutocorrelationSimilarity = 0.5f,
            seqAllowedFrequencyChange = 0.1f,
            seqLockInLength = 2,
            harmonicAllowedTolerance = 0.1f,
            harmonicMeanRadiusLimit = 5.7f,
            harmonicMaxGap = 3,
            harmonicRequiredPeakToNoiseRatio = 5f,
            harmonicRequiredRelativeThreshold = 0.0001f,
            harmonicCheckRangeMin = -4,
            harmonicCheckRangeMax = 4
        )
    }

    private suspend fun run() = withContext(Dispatchers.IO) {
        pitchFinder.start()

        var result = PitchFinderResult(
            chunkSize = if (onFrequencyDetected == null) 0 else pref.windowSize.value
        )

        lateinit var freqEvaluator: FrequencyEvaluator
        // by setting a config change signal, we ensure that the freqEvaluator is created
        // within the first loop cycle.
        configChangeSignalChannel.trySend(true)

        while (isActive) {
            val configChanged = configChangeSignalChannel.tryReceive().getOrNull() ?: false
            if (configChanged) {
                if (pref.windowSize.value != result.chunkSize && onFrequencyDetected != null) {
                    result = PitchFinderResult(chunkSize = pref.windowSize.value)
                }
                freqEvaluator = FrequencyEvaluator(
                    pref.numMovingAverage.value,
                    pref.toleranceInCents.value.toFloat(),
                    pref.pitchHistoryNumFaultyValues.value,
                    pref.maxNoise.value,
                    pref.minHarmonicEnergyContent.value,
                    pref.sensitivity.value.toFloat(),
                    musicalScale.value,
                    instrument.value
                )
            }

            val success = if (onFrequencyDetected == null) {
                pitchFinder.obtainResultSimple(result)
            } else {
                pitchFinder.obtainResult(result)
            }

            if (success) {
                val userDefinedTargetNoteUpdate = userDefinedTargetNoteChannel.tryReceive()
                if (userDefinedTargetNoteUpdate.isSuccess)
                    userDefinedTargetNote = userDefinedTargetNoteUpdate.getOrNull()

                val freqEvalResult = freqEvaluator.evaluate(
                    result,
                    userDefinedTargetNote
                )

                withContext(Dispatchers.Main) {
                    onFrequencyDetected?.onFrequencyDetected(result)
                    onFrequencyEvaluated.onFrequencyEvaluated(freqEvalResult)
                }
            }
        }
        pitchFinder.stop()
    }

    fun setUserDefinedTargetNote(musicalNote: MusicalNote?) {
        userDefinedTargetNoteChannel.trySend(musicalNote)
    }

    suspend fun storeCurrentWaveWriterSnapshot() {
        if (enableWaveWriter) {
            mutex.withLock {
                val numExpectedSamples =
                    pitchFinder.sampleRate * pref.waveWriterDurationInSeconds.value
                storedSamples = FloatArray(numExpectedSamples)
                storedSampleRate = pitchFinder.getSamples(storedSamples)
//                val numSamples =
//                    samples.indexOfFirst { it > 1e6 }.takeUnless { it == -1 } ?: samples.size
            }
        } else {
            mutex.withLock {
            storedSamples = floatArrayOf()
                storedSampleRate = 0
            }
        }
        //   waveWriter.storeSnapshot()
    }

    suspend fun writeStoredWaveWriterSnapshot(context: Context, uri: Uri) {
        mutex.withLock {
            val numSamples =
                storedSamples
                    .indexOfFirst { it > 1e6 }.takeUnless { it == -1 }
                    ?: storedSamples.size
            if (numSamples > 0) {
                writeWave(context, uri, storedSampleRate, storedSamples, numSamples)
                //  waveWriter.writeStoredSnapshot(context, uri, sampleRate)
            }
        }
    }
}
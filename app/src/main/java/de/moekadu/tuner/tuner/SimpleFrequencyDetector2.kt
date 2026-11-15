package de.moekadu.tuner.tuner

import de.moekadu.tuner.misc.DefaultValues
import de.moekadu.tuner.misc.MemoryPool
import de.moekadu.tuner.notedetection.AcousticZeroWeighting
import de.moekadu.tuner.notedetection.FrequencyDetectionCollectedResults
import de.moekadu.tuner.notedetection.FrequencyDetectionResultCollector
import de.moekadu.tuner.notedetection.FrequencyEvaluatorSimple
import de.moekadu.tuner.notedetection.launchSoundSourceJob
import de.moekadu.tuner.notedetection.testFunction
import de.moekadu.tuner.pitchfinder.PitchFinder
import de.moekadu.tuner.pitchfinder.PitchFinderResult
import de.moekadu.tuner.preferences.PreferenceResources
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.cancelAndJoin
import kotlinx.coroutines.channels.BufferOverflow
import kotlinx.coroutines.channels.Channel
import kotlinx.coroutines.coroutineScope
import kotlinx.coroutines.flow.collectLatest
import kotlinx.coroutines.flow.consumeAsFlow
import kotlinx.coroutines.flow.flowOn
import kotlinx.coroutines.flow.map
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext

/** Simple frequency detector.
 * This does not listen to changes of preferences and only detects frequencies, not notes.
 * @note Tuner starts after calling `connect()` and pauses when calling `disconnect()`.
 * @param scope Coroutine scope where to run the frequency detection.
 * @param onFrequencyAvailable Callback which is called on Dispatchers.Main, when a new frequency
 *   becomes available.
 * @param pref Preferences from which we take the detection parameters.
 */
class SimpleFrequencyDetector2(
    private val scope: CoroutineScope,
    private val onFrequencyAvailable: (frequency: Float) -> Unit,
    private val pref: PreferenceResources
) {
    private val pitchFinder = PitchFinder()

//    private enum class Command { Reconnect, Disconnect }
//    private val channel = Channel<Command>(Channel.CONFLATED)
    private val startStopChannel = Channel<Boolean>(Channel.CONFLATED)

    private var job: Job? = null

    init {
        scope.launch(Dispatchers.IO) {
            for (s in startStopChannel) {
                job?.cancelAndJoin()
                job = null
                val s2 = startStopChannel.tryReceive().getOrNull()
                if (s2 == true || (s2 == null && s))
                    job = scope.launch { run() }
            }
        }
//        scope.launch {
//            channel.consumeAsFlow()
//                .collectLatest { command ->
//                    if (this@launch.isActive && command == Command.Reconnect)
//                        run()
//                    // Log.v("Tuner", "Tuner: after 'if run'")
//                }
//        }
    }

    /** Start frequency detection. */
    fun connect() {
        startStopChannel.trySend(true)
    }

    /** Pause frequency detection. */
    fun disconnect() {
        startStopChannel.trySend(false)
    }

    fun finalize() {
        pitchFinder.finalize()
    }

    private suspend fun run() = withContext(Dispatchers.IO) {
        pitchFinder.updateParameters(
            chunkSize = pref.windowSize.value,
            overlap = pref.overlap.value,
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

        val freqEvaluator = FrequencyEvaluatorSimple(
            pref.numMovingAverage.value,
            pref.pitchHistoryNumFaultyValues.value,
            pref.maxNoise.value,
            pref.minHarmonicEnergyContent.value,
            pref.sensitivity.value.toFloat()
        )

        val result = PitchFinderResult(chunkSize = 0)

        while (isActive) {
            val success = pitchFinder.obtainResultSimple(result)
            if (success) {
                val freqEvalResult = freqEvaluator.evaluate(result)
                withContext(Dispatchers.Main) {
                    onFrequencyAvailable(freqEvalResult)
                }
            }
        }
    }
}
package de.moekadu.tuner.pitchfinder

class PitchFinder {
    private var cppObject = initJNI()

    val sampleRate get() = getSampleRate(cppObject)
    fun updateParameters(
            // general parameters
        chunkSize: Int,
        overlap: Float,
        frequencyMin: Float,
        frequencyMax: Float,
        // sequence parameters
        seqRequiredAutocorrelationSimilarity: Float,
        seqAllowedFrequencyChange: Float,
        seqLockInLength: Int,
        // harmonic finder parameters
        harmonicAllowedTolerance: Float,
        harmonicMeanRadiusLimit: Float,
        harmonicMaxGap: Int,
        harmonicRequiredPeakToNoiseRatio: Float,
        harmonicRequiredRelativeThreshold: Float,
        harmonicCheckRangeMin: Int,
        harmonicCheckRangeMax: Int
    ) {
        updateParameters(
            cppObject = cppObject,
            chunkSize = chunkSize,
            overlap = overlap,
            frequencyMin = frequencyMin,
            frequencyMax = frequencyMax,
            // sequence parameters
            seqRequiredAutocorrelationSimilarity = seqRequiredAutocorrelationSimilarity,
            seqAllowedFrequencyChange = seqAllowedFrequencyChange,
            seqLockInLength = seqLockInLength,
            // harmonic finder parameters
            harmonicAllowedTolerance = harmonicAllowedTolerance,
            harmonicMeanRadiusLimit = harmonicMeanRadiusLimit,
            harmonicMaxGap = harmonicMaxGap,
            harmonicRequiredPeakToNoiseRatio = harmonicRequiredPeakToNoiseRatio,
            harmonicRequiredRelativeThreshold = harmonicRequiredRelativeThreshold,
            harmonicCheckRangeMin = harmonicCheckRangeMin,
            harmonicCheckRangeMax = harmonicCheckRangeMax
        )
    }

    fun obtainResult(result: PitchFinderResult): Boolean {
        return obtainResult(
            cppObject = cppObject,
            spectrumSquared = result.spectrumSquared,
            autocorrelation = result.autocorrelation,
            harmonics = result.harmonicFrequencies,
            resultsFloatingPoint = result.resultFloatingPoint,
            resultsInteger = result.resultInteger
            )
    }

    fun obtainResultSimple(result: PitchFinderResult): Boolean {
        return obtainResultSimple(
            cppObject = cppObject,
            resultsFloatingPoint = result.resultFloatingPoint,
            resultsInteger = result.resultInteger
        )
    }

    /** Set duration in seconds to directly access samples.
     * Samples can be accessed then via getSamples.
     * @param durationInSeconds Duration in seconds. Number of samples depends on the
     *   sample rate.
     */
    fun setExtraSamplesBufferDuration(durationInSeconds: Float) {
        setExtraSamplesBufferDuration(cppObject, durationInSeconds)
    }

    /** Get latest samples.
     * @param samples Samples where we copy the latest samples. If not enough samples
     *   available, the remaining samples are filled with 2e6, so you can check
     *   the number of samples by finding the first value e.g. > 1e6.
     * @return Sample rate.
     */
    fun getSamples(samples: FloatArray): Int {
        return getSamples(cppObject, samples)
    }

    fun start(): Boolean {
        return start(cppObject)
    }

    fun stop() {
        return stop(cppObject)
    }

    fun finalize() {
//        Log.v("Metronome", "OboeMetronome: finalize")
        if (cppObject != 0L)
            cleanupJNI(cppObject)
        cppObject = 0L
    }

    private external fun initJNI(): Long
    private external fun cleanupJNI(cppObject: Long)

    private external fun updateParameters(
        cppObject: Long,
        // general parameters
        chunkSize: Int,
        overlap: Float,
        frequencyMin: Float,
        frequencyMax: Float,
        // sequence parameters
        seqRequiredAutocorrelationSimilarity: Float,
        seqAllowedFrequencyChange: Float,
        seqLockInLength: Int,
        // harmonic finder parameters
        harmonicAllowedTolerance: Float,
        harmonicMeanRadiusLimit: Float,
        harmonicMaxGap: Int,
        harmonicRequiredPeakToNoiseRatio: Float,
        harmonicRequiredRelativeThreshold: Float,
        harmonicCheckRangeMin: Int,
        harmonicCheckRangeMax: Int
    )

    private external fun start(cppObject: Long): Boolean
    private external fun stop(cppObject: Long)

    private external fun obtainResult(cppObject: Long,
                                      spectrumSquared: FloatArray,
                                      autocorrelation: FloatArray,
                                      harmonics: FloatArray,
                                      resultsFloatingPoint: FloatArray,
                                      resultsInteger: LongArray
    ): Boolean

    private external fun obtainResultSimple(cppObject: Long,
                                            resultsFloatingPoint: FloatArray,
                                            resultsInteger: LongArray
    ): Boolean

    private external fun getSampleRate(cppObject: Long): Int

    private external fun setExtraSamplesBufferDuration(cppObject: Long, durationInSeconds: Float)

    /** Get latest samples.
     * @param samples Samples where we copy the latest samples. If not enough samples
     *   available, the remaining samples are filled with 2e6, so you can check
     *   the number of samples by finding the first value e.g. > 1e6.
     * @return Sample rate.
     */
    private external fun getSamples(cppObject: Long, samples: FloatArray): Int

    companion object {
        init {
            System.loadLibrary("pitchfindercxx")
        }
    }
}
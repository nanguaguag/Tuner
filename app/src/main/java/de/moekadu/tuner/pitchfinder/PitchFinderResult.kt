package de.moekadu.tuner.pitchfinder

class PitchFinderResult(val chunkSize: Int) {
    val autocorrelation = FloatArray(chunkSize)
    val spectrumSquared = FloatArray(chunkSize / 2 + 1)
    /** We store at max the harmonic 127.
     * Not all values necessarily contain values. Stop reading when a 0 appears.
     */
    val harmonicFrequencies = FloatArray(128)

    val numHarmonicFrequencies: Int get() {
        val i = harmonicFrequencies.indexOfFirst { it == 0f }
        return if (i < 0) harmonicFrequencies.size else i
    }

    /** Memory for scalar floating point results.
     * [0] -> frequency
     * [1] -> dt
     * [2] -> df
     * [3] -> rms
     * [4] -> absolute spectrum energy of harmonics
     * [5] -> spectrum energy of harmonics relative to total signal energy
     * [6] -> minimum value in squared spectrum
     * [7] -> maximum value in squared spectrum
     * [8] -> minimum value in autocorrelation
     * [9] -> maximum value in autocorrelation
     */
    val resultFloatingPoint = FloatArray(10)

    /** Memory for scalar integer point results.
     * [0] -> Absolute index of underlying first sample (samples start index).
     */
    val resultInteger = LongArray(1)

    val frequency get() = resultFloatingPoint[0]
    val dt get() = resultFloatingPoint[1]
    val df get() = resultFloatingPoint[2]
    val rootMeanSquare get() = resultFloatingPoint[3]
    val harmonicEnergyAbsolute get() = resultFloatingPoint[4]
    val harmonicEnergyRelative get() = resultFloatingPoint[5]

    val spectrumSquaredMin get() = resultFloatingPoint[6]
    val spectrumSquaredMax get() = resultFloatingPoint[7]

    val autocorrelationMin get() = resultFloatingPoint[8]
    val autocorrelationMax get() = resultFloatingPoint[9]

    val samplesStartIndex get() = resultInteger[0]

    val noise: Float get() {
        return if (autocorrelation.size < 2) 0f else 1f - autocorrelation[1] / autocorrelation[0]
    }
}
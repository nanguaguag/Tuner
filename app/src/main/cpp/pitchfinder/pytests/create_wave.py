import scipy.io.wavfile
import numpy

import matplotlib.pyplot as plt

def create_sine():
    filename = "sinewave.wav"

    duration = 0.005 # s
    samplerate = 48000 # hz
    freq_left = 150 # hz
    freq_right = 150 # hz

    num_samples = round(samplerate * duration)

    timestamps = numpy.linspace(0, duration, num_samples, endpoint=False)

    data = numpy.empty([num_samples, 2], dtype=numpy.int16)
    #maxv = 2147483646
    maxv = 32766
    #maxv = 1.0

    print(timestamps.shape)
    print(data.shape)
    data[:,0] = maxv * numpy.sin(2 * numpy.pi * freq_left * timestamps)
    data[:,1] = maxv * numpy.sin(2 * numpy.pi * freq_right * timestamps)

    scipy.io.wavfile.write(filename, samplerate, data)

    fig, ax = plt.subplots()
    ax.plot(data[:,0])
    ax.plot(data[:,1])
    plt.show()
create_sine()

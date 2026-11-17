import pitchfinder
import numpy
import matplotlib.pyplot as plt

max_detects = 100000
sample_rate = 48000
frequency = 1000
num_samples = sample_rate // 2

dt = 1 / sample_rate
times = dt * numpy.arange(num_samples)
samples = numpy.sin(2 * numpy.pi * frequency * times)

print(f"Number of samples: {len(samples)}")
chunk_generator = pitchfinder.ChunkGenerator(samples)

chunk_size = 1024
drop = chunk_size // 2

pitch_finder = pitchfinder.PitchFinder(chunk_size, sample_rate)

_, chunk = chunk_generator.obtain(chunk_size, drop)

fig = plt.figure()
ax = fig.add_subplot(111)

detect_index = 0
while len(chunk) == chunk_size and detect_index < max_detects:
    detect_index += 1
    r = pitch_finder.detect_autocorrelation_based(chunk)
    ac = r.autocorrelation()
    ax.plot(dt*numpy.arange(len(chunk)), chunk, label=f"c = {detect_index}")
    ax.plot(dt*numpy.arange(len(ac)), ac, label=f"i = {detect_index}")
    print(f"Detected frequency: ", r.frequency)

    _, chunk = chunk_generator.obtain(chunk_size, drop)

ax.grid()
ax.legend()
plt.show(block=False)
input()

import pitchfinder
import numpy
import matplotlib.pyplot as plt

max_detects = 1
sample_rate = 48000
frequency = 1000
num_samples = 1024

dt = 1 / sample_rate
times = dt * numpy.arange(num_samples)
samples = numpy.sin(2 * numpy.pi * frequency * times)

print(f"Number of samples: {len(samples)}")

autocorrelation = pitchfinder.autocorrelation(samples)

fig = plt.figure()
ax = fig.add_subplot(111)

ax.plot(dt*numpy.arange(len(samples)), samples, label="signal")
ax.plot(dt*numpy.arange(len(autocorrelation)), autocorrelation, label="autocorrelation")

ax.grid()
ax.legend()
plt.show()

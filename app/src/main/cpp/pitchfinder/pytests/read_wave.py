import pitchfinder
import matplotlib.pyplot as plt

sample_rate, samples = pitchfinder.read_wave("sinewave.wav")

print(f"Sample rate: {sample_rate}")
print(f"Number of samples: {samples.shape[0]}")

fig, ax = plt.subplots()

ax.plot(samples)
ax.grid()

plt.show(block=False)
input("Enter to close")
plt.close("all")

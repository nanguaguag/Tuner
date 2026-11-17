import pitchfinder

wave_file = "sinewave.wav"
sample_rate, samples = pitchfinder.read_wave(wave_file)

chunk_generator = pitchfinder.ChunkGenerator(samples)

inext, data = chunk_generator.obtain(10, drop=1)
print(inext, data)

inext, data = chunk_generator.obtain(10, drop = 1)
print(inext, data)


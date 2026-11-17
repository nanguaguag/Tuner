import numpy

class SineWave:
    """Class with sine waves."""

    def __init__(self, base_frequency, harmonics=[1.0,0.3, 0.5], signal_duration=0.5, samplerate=44100, random_phase=0):
        """Create sine wave.
        """
        self.frequency = base_frequency
        self.harmonics = harmonics
        self.signal_duration = signal_duration
        self.samplerate = samplerate

        self.phase = random_phase * (2 * numpy.random.rand(len(self.harmonics)) - 1)
        for i in range(len(self.harmonics)):
            print(f"- Harmonic {i:2d}: amp = {self.harmonics[i]:3.1f}, phase = {self.phase[i]*180/numpy.pi:3.1f}°")
        
    def __len__(self):
        """Return number of valid values."""
        return round(self.samplerate * self.signal_duration)

    def __repr__(self):
        """Return representation of the object."""
        return f'SineWave: f={self.frequency}Hz'
    
    def get_samplerate(self):
        """Return sample rate."""
        return self.samplerate

    def get_dt(self):
        """Return time step."""
        return 1.0 / self.samplerate

    def _time_steps(self, size=None, offset = 0):
        if size is None:
            iend = self.__len__()
        else:
            iend = offset + size
        times = self.get_dt() * numpy.arange(offset, iend)
        return times
    
    def get(self, size=None, offset = 0):
        """Get array with data.

        Args:
        - size: Number of required values or None to obtain all.
        - offset: Start index. 

        Returns: numpy array of requested with data, starting from offset.
        """
        times = self._time_steps(size, offset)
        data = numpy.zeros(times.shape)
        for h,a in enumerate(self.harmonics):
            data += a * numpy.sin(self.frequency * (h+1) * 2 * numpy.pi * times)
        return data

    def show(self):
        """Plot a representation of the contained data."""
        import matplotlib.pyplot as plt
        fig = plt.figure()

        ax = fig.add_subplot(111)
        ax.plot(self._time_steps(), self.get(), "b")
        # fig.suptitle(self.filename)
        plt.show()

if __name__ == "__main__":

    s = SineWave(31, [1,0.3,0.5,0.6])

    s.show()

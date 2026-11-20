import pitchfinder
import numpy
import os
import argparse

class Snippet:
    """Class organizing sample data coming from a wave file."""

    def __init__(self, filename, start_index = 0, end_index = None):
        """Init snippet.

        Args:
        - filename: Wave file with special name convention.
            "name_f{freq}Hz_n{num}", where {freq} is the theoretical frequency
            in Hz and {num} is a counter for files where the name is the same
            otherwise.
        - start_index: Index in wave file of first valid data point.
        - end_index: Index in wave file of last valid data point (excluded). Negative values
            count from the end. None, to keep values until the end.
        - frequency: Pitch frequency contained in sound file.
        """

        self.filename = filename
        self.start_index = start_index
        self.end_index = end_index
        self.name, self.frequency, self.number = self._analyze_filename(filename)

        self.loaded = False

    def __len__(self):
        """Return number of valid values."""
        self._load_data()
        return self.end_index - self.start_index

    def __repr__(self):
        """Return representation of the object."""
        return f'{self.name}: f={self.frequency}Hz, n={self.number}' # in file "{self.filename}"

    def _analyze_filename(self, filename):
        parts = os.path.splitext(os.path.basename(filename))[0].split("_")
        name = parts[0]
        num = 1
        freq = -1
        for p in parts[1:]:
            if p.startswith("f") and p.endswith("Hz"):
                freq = int(p[1:-2])
            elif p.startswith("n"):
                num = int(p[1:])
        return name, freq, num

    def _load_data(self):
        if not self.loaded:
            self.samplerate, self.data = pitchfinder.read_wave(self.filename)
            #resolve end index
            if self.end_index is None:
                self.end_index = len(self.data)
            elif self.end_index < 0:
                self.end_index = len(self.data) + self.end_index

            self.end_index = min(self.end_index, len(self.data))
            self.loaded = True

    def get_samplerate(self):
        """Return sample rate."""
        self._load_data()
        return self.samplerate

    def get_dt(self):
        """Return time step."""
        self._load_data()
        return 1.0 / self.samplerate

    def get(self, size=None, offset = 0):
        """Get array with data.

        Args:
        - size: Number of required values or None to obtain all.
        - offset: Offset from first valid value to obtain the data.

        Returns: numpy array of requested with data, starting from self.start_idex + offset.
        Raises: RuntimeError if not enough data values available.
        """
        self._load_data()
        if size is None:
            ibegin = min(self.start_index + offset, self.end_index)
            iend = self.end_index
        elif self.start_index + size + offset > self.end_index:
            raise RuntimeError("Snippet.get: Requesting more data than available.\n"
                               + f'  filename        : {self.filename}\n'
                               + f'  requested values: {size}\n'
                               + f'  offset          : {offset}\n'
                               + f'  available values: {self.end_index - self.start_index}')
        else:
            ibegin = self.start_index + offset
            iend = ibegin + size
        return self.data[ibegin:iend]

    def show(self):
        """Plot a representation of the contained data."""
        import matplotlib.pyplot as plt
        self._load_data()
        fig = plt.figure()

        ax = fig.add_subplot(111)
        ax.plot(numpy.arange(0, self.start_index, 1), self.data[:self.start_index], "r")
        ax.plot(numpy.arange(self.start_index, self.end_index, 1), self.data[self.start_index:self.end_index], "b")
        ax.plot(numpy.arange(self.end_index, len(self.data), 1), self.data[self.end_index:], "r")
        fig.suptitle(self.filename)
        plt.show(block=False)
        input("Enter to continue")

if __name__ == "__main__":
    
    #for s in snippets:
    #    print(s)
    #    s.show()
    p = argparse.ArgumentParser("Plot snippet")
    p.add_argument('filename')
    args = p.parse_args()

    s = Snippet(args.filename)
    s.show()

    #snippets[17].show()
    #plot_many_snippets()

    #print(f"Length of snippet: {len(snippet)}")
    #snippet.get(100000)

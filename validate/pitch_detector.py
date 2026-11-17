import pitchfinder

class PitchDetector:

    def __init__(
            self,
            chunk_size,
            sample_rate,
            loss_compensation,
            seq_paras,
            harmonic_finder_paras,
            variant
    ):
        self._chunk_size = chunk_size
        self.loss_compensation = loss_compensation
        self.harmonic_finder_paras = harmonic_finder_paras
        self.pitch_finder = pitchfinder.PitchFinder(
            chunk_size = chunk_size,
            sample_rate = sample_rate,
            loss_compensation = loss_compensation,
            seq_paras = seq_paras,
            harmonic_finder_paras = harmonic_finder_paras,
        )
        self.variant = variant

    def chunk_size(self) -> int:
        return self._chunk_size

    def detect(self, samples, samples_start_index, previous: Optional[pitchfinder.PitchFinderResult]) -> pitchfinder.PitchFinderResult:
        if self.variant == "autocorrelation":
            r = self.pitch_finder.detect_autocorrelation_based(
                samples,
                samples_start_index,
                previous
            )
        elif self.variant == "autocorrelation and spectrum":
            r = self.pitch_finder.detect_autocorrelation_and_spectrum_based(
                samples,
                samples_start_index,
                previous
            )
        else:
            raise RuntimeError(f"Invalid pitch detector variant: \"{self.variant}\", available variants are \"autocorrelation\" or \"autocorrelation and spectrum\".")
        return r

    def create_harmonic_finder(self, result: pitchfinder.PitchFinder, previous: Optional[pitchfinder.PitchFinder]) -> Optional[pitchfinder.HarmonicFinder]:
        if self.variant == "autocorrelation":
            return None
        elif self.variant == "autocorrelation and spectrum":
            return self.pitch_finder.create_harmonic_finder(result, previous)
        else:
            raise RuntimeError(f"Invalid pitch detector variant: \"{self.variant}\", available variants are \"autocorrelation\" or \"autocorrelation and spectrum\".")
        

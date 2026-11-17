import tabular

import pitchfinder

class ValidationResult:
    def __init__(self, target_pitch):
        self.target_pitch = target_pitch
        self.frequencies = []

    def add_result(self, frequency):
        self.frequencies.append(frequency)

    def num_success(self, tolerance = 0.05):
        count = 0
        for f in self.frequencies:
            if abs(f - self.target_pitch) / self.target_pitch < tolerance:
                count += 1
        return count
    
    def num_total(self):
        return len(self.frequencies)

    def success_rate(self, tolerance = 0.05):
        return self.num_success(tolerance) / self.num_total()
    
def validate(samples, target_pitch, detector: Detector, overlap, tolerance=0.05):
    """Validate a sound track.

    Args:
    - samples: Samples.
    - target_pitch: Target pitch frequency.
    - detector: Pitch detector which is tested.
    - overlap: Overlap between two succeeding chunks.
    - tolerance: Allowed tolerance for a detected frequency to be correct.

    Return: Validation result.
    """
    
    chunk_gen = pitchfinder.ChunkGenerator(samples)
    drop = round(detector.chunk_size() * (1 - overlap))

    sample_index, chunk = chunk_gen.obtain(detector.chunk_size(), drop)
    detection_result = None

    result = ValidationResult(target_pitch)
    
    while len(chunk) == detector.chunk_size():
        detection_result = detector.detect(chunk, sample_index, detection_result)
        result.add_result(detection_result.frequency)

        sample_index, chunk = chunk_gen.obtain(detector.chunk_size(), drop)

    return result

def validate_list_tabular(snippets, overlap, detector_factories):
    results = []
    tab = tabular.Tabular(len(detector_factories))
    print(tab.sep())
    print(tab.title())
    print(tab.sep("="))
    count_tot = [0] * len(detector_factories)
    count_suc = [0] * len(detector_factories)
    
    for snippet_index, snippet in enumerate(snippets):
        counts = []
        percents = []
        for i, factory in enumerate(detector_factories):
            detector = factory(snippet.get_samplerate())
            result = validate(snippet.get(), snippet.frequency, detector, overlap)

            results.append(result)
            counts.append(result.num_total())
            percents.append(100 * result.num_success() / result.num_total())
            count_tot[i] += result.num_total()
            count_suc[i] += result.num_success()
        print(tab.line(snippet_index+1, snippet.name, snippet.frequency, counts, percents))

    percents_tot = []
    for s, t in zip(count_suc,count_tot):
        percents_tot.append(100 * s / t)

    print(tab.sep("="))
    print(tab.summary(count_tot, percents_tot))
    print(tab.sep())

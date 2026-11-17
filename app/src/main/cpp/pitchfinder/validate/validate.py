import pitch_detector
import pitchfinder

import plot_snippet_chunks
import validate_list_tabular
import harmonics
import snippet_database
import snippet

import sys
import numpy
    
def create_pitch_detector(
        sample_rate,
        chunk_size,
        loss_compensation,
        seq_paras,
        harmonic_finder_paras,
        variant
):
    return pitch_detector.PitchDetector(
        chunk_size,
        sample_rate,
        loss_compensation,
        seq_paras,
        harmonic_finder_paras,
        variant

    )

def print_help():
    print("""Validate, usage:

  python validate.py {tool} [snippet index, wave file] [options] [texfilename]

  Available tools:
  - table: To print a table to the terminal with validation results.
  - plot: To plot the results for a single snippet or wave file.
  - harmonics: To plot found harmonics for a single snippet or wave file.
      Different base frequencies are tested.

  Options:
  -chunk: Chunk size for frequency detection must be power of 2.
      e.g. 4096. Default is 4096.
  -overlap: Overlap between two succeeding chunks, must be larger
      than 0 and smaller than 1. 1 means no overlap. Default is
      0.5.

  texfilename: Name of latex output file when using plot.

  Examples:
    Print table for all available snippets:
       python validate.py table

    Print table for a single wave file:
       python validate.py table test_wave.wav

    Table with overlap 0.7, and chunk size 8192:
       python validate.py table -overlap 0.7 -chunk 8192

    Plot results of snippet 5 to file:
       python validate.py plot 5

    Plot results of file test_wave.wav to file:
       python validate.py plot test_wave.wav

    Plot harmonics of snippet 2, chunk 3:
       python validate.py harmonics 2 3
    """)
    
def command_line():
    chunk_size = [4096]
    overlap = [0.5]
    variant = "help"
    snippet_option = "all"
    chunk_index_option = "all"
    outfile = ""

    parsing_section = ""
    parsing_section_index = 0
    
    for c in sys.argv:
        if c == "--help":
            variant = "help"
            break
        if c == "table":
            variant = "table"
            parsing_section = "table"
            parsing_section_index = 0
            snippet_option_option = "all"
        elif c == "plot":
            variant = "plot"
            parsing_section = "plot"
            parsing_section_index = 0
            snippet_option = None
            chunk_index_option = "all"
        elif c == "harmonics":
            variant = "harmonics"
            parsing_section = "harmonics"
            parsing_section_index = 0
            snippet_option = None
            chunk_index_option = "2" # one based
        elif c == "-overlap":
            parsing_section = "overlap"
            overlap = []
        elif c == "-chunk":
            parsing_section = "chunk"
            chunk_size = []
        elif parsing_section == "harmonics":
            if parsing_section_index == 0:
                snippet_option = c
            elif parsing_section_index == 1:
                chunk_index_option = c
            elif parsing_section_index == 2:
                outfile = c
            parsing_section_index += 1
        elif parsing_section in ["plot", "table"]:
            if parsing_section_index == 0:
                snippet_option = c
            elif parsing_section_index == 1:
                outfile = c
            parsing_section_index += 1
        elif parsing_section == "chunk":
            chunk_size.append(int(c))
        elif parsing_section == "overlap":
            overlap.append(float(c))

    if snippet_option == "all":
        snippets = snippet_database.snippets
    else:
        try:
            index = int(snippet_option) - 1
            snippets = [snippet_database.snippets[index]]
        except:
            snippets = [snippet.Snippet(c)]

    chunk_index_file_extension = ""
    if chunk_index_option != "all":
        chunk_index = int(chunk_index_option) - 1
        chunk_index_file_extension = f"_chunk{chunk_index + 1}"

    if outfile == "":
        outfile = f"plots/snippet_{snippet_option}{chunk_index_file_extension}.tex"

    factories = []
    for cs in chunk_size:
        factories += [
            lambda sample_rate, cs=cs : create_pitch_detector(
                sample_rate = sample_rate,
                chunk_size = cs,
                loss_compensation = 0,
                seq_paras = pitchfinder.SequenceParas(
                    required_autocorrelation_similarity = 0.5,
                    allowed_frequency_change = 0.1,
                    lockin_length = 2
                ),
                harmonic_finder_paras = pitchfinder.HarmonicFinderParas(
                    allowed_tolerance = 0.11,
                    mean_radius_limit = 15,
                    max_gap = 3,
                    required_peak_to_noise_ratio = 2,
                    required_relative_threshold = 0.2,
                    harmonic_check_range = [-2,4]
                ),
                variant = "autocorrelation"
            ),
            lambda sample_rate, cs=cs : create_pitch_detector(
                sample_rate = sample_rate,
                chunk_size = cs,
                loss_compensation = 0,
                seq_paras = pitchfinder.SequenceParas(
                    required_autocorrelation_similarity = 0.5,
                    allowed_frequency_change = 0.1,
                    lockin_length = 2
                ),
                harmonic_finder_paras = pitchfinder.HarmonicFinderParas(
                    allowed_tolerance = 0.1,
                    mean_radius_limit = 5.7,
                    max_gap = 3,
                    required_peak_to_noise_ratio = 5,
                    required_relative_threshold = 0.0001,
                    harmonic_check_range = [-4,4],
                    window_type = "rectangular"
                ),
                variant = "autocorrelation and spectrum"
            ),
            #lambda sample_rate, cs=cs : create_pitch_detector(
            #    sample_rate = sample_rate,
            #    chunk_size = cs,
            #    loss_compensation = 0,
            #    seq_paras = pitchfinder.SequenceParas(
            #        required_autocorrelation_similarity = 0.5,
            #        allowed_frequency_change = 0.1,
            #        lockin_length = 2
            #    ),
            #    harmonic_finder_paras = pitchfinder.HarmonicFinderParas(
            #        allowed_tolerance = 0.12,
            #        mean_radius_limit = 5.7,
            #        max_gap = 3,
            #        required_peak_to_noise_ratio = 5,
            #        required_relative_threshold = 0.0001,
            #        harmonic_check_range = [-4,4]
            #    ),
            #    variant = "autocorrelation and spectrum"
            #),
        ]

    if variant == "help":
        print_help()
    elif variant == "table":            
        validate_list_tabular.validate_list_tabular(
            snippets,
            overlap[0],
            factories
        )
    elif variant == "plot":
        plot_snippet_chunks.plot_snippet_chunks(
            snippet = snippets[0],
            overlap = overlap[0],
            texfilename = outfile,
            factories = factories
        )
    elif variant == "harmonics":
        harmonics.plot_for_different_base_frequencies(
            texfilename = outfile,
            snippet = snippets[0],
            overlap = overlap[0],
            chunk_index = chunk_index,
            factory = factories[-1]
        )
    else:
        raise RuntimeError(f"Invalid variant: {variant}")

command_line()
    

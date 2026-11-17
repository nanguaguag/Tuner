
import pitchfinder

import snippet_database
import sine_waves
import snippet
import plot

from dataclasses import dataclass 
import numpy

@dataclass
class Result:
    samples: numpy.ndarray
    df: float
    spectrum: numpy.ndarray
    spl: numpy.ndarray
    time_shift: float
    samples_previous: numpy.ndarray | None
    spectrum_previous: numpy.ndarray | None
    spl_previous: numpy.ndarray | None

class HarmonicLine:
    def __init__(self):
        self.frequency = []
        self.spl = []

    def add(self, f, spl):
        self.frequency.append(f)
        self.spl.append(spl)

#def zeropadded_spectrum(chunk):
#    chunk_zero_padded = numpy.zeros((2 * len(chunk)))
#    chunk_zero_padded[0:len(chunk)] = chunk
#    spec = pitchfinder.spectrum(chunk_zero_padded)
#    return spec

# def prepare_chunks(
#         snippet: snippet.Snippet,
#         chunk_index: int,
#         chunk_size: int,
#         overlap: float
# ):
#     samplerate = snippet.get_samplerate()
#     dt = 1 / samplerate
#     chunk_gen = pitchfinder.ChunkGenerator(snippet.get())
#     drop = round(chunk_size * (1 - overlap))
# 
#     # forward to selected chunk
#     sample_index_prev = 0
#     chunk_prev = None
#     sample_index = 0
#     chunk = None
#     for i in range(chunk_index + 1):
#         chunk_prev  = chunk
#         sample_index_prev = sample_index
#         sample_index, chunk = chunk_gen.obtain(chunk_size, drop)
# 
#     spectrum = zeropadded_spectrum(chunk)
#     spectrum_prev = None if chunk_prev is None else zeropadded_spectrum(chunk_prev)
# 
#     df = 1 / (2 * dt * len(chunk))
#     time_shift = dt * (sample_index - sample_index_prev)
# 
#     spec_sqr = numpy.abs(spectrum)**2
#     max_spec_sqr = numpy.max(spec_sqr)
# 
#     spec_sqr_previous = None
#     if spectrum_prev is not None:
#         spec_sqr_previous = numpy.abs(spectrum_prev)**2
#         max_spec_sqr = max(max_spec_sqr, numpy.max(spec_sqr_previous))
#         
#     min_allowed_spec_sqr = max_spec_sqr / 1e16
# 
#     spec_sqr_to_spl = lambda ssqr : 10 * numpy.log10(numpy.maximum(ssqr, min_allowed_spec_sqr))
#     
#     spl = spec_sqr_to_spl(spec_sqr)
#     spl_previous = None if spec_sqr_previous is None else spec_sqr_to_spl(spec_sqr_previous)
#     
#     return Result(
#         chunk, df, spectrum, spl, time_shift, chunk_prev, spectrum_prev, spl_previous
#     )

def get_xticks(fmax):
    xstep = 10
    if fmax < 100:
        xstep = 20
    elif fmax < 500:
        xstep = 100
    elif fmax < 1000:
        xstep = 200
    elif fmax < 1800:
        xstep = 250
    elif fmax < 2500:
        xstep = 500
    elif fmax < 5000:
        xstep = 1000
    elif fmax < 10000:
        xstep = 2000
    else:
        xstep = 5000
    # print("XSTEP: " , xstep, fmax)
    xticks = list(range(0,round(fmax), xstep))

    xlabels = []
    for t in xticks:
        xlabels.append(f"{t} Hz")
    return xticks, xlabels

def get_yticks(spl_min, spl_max):
    dspl = spl_max - spl_min
    yticks_step = 50
    if dspl < 5:
        yticks_step = 2
    elif dspl < 8:
        yticks_step = 2
    elif dspl < 14:
        yticks_step = 3
    elif dspl < 20:
        yticks_step = 5
    elif dspl < 30:
        yticks_step = 8
    elif dspl < 50:
        yticks_step = 10            
    elif dspl < 80:
        yticks_step = 20            
    elif dspl < 100:
        yticks_step = 30

    yt = spl_max
    yticks = []
    ylabels = []
    while yt >= spl_min:
        yticks.append(yt)
        ylabels.append(f"{round(yt)} dB")
        yt -= yticks_step
    return yticks, ylabels

def plot_closeup(spl_range, yticks, ylabels, spl, spl_previous, spl_max, df, harmonic):

    idx = harmonic.frequency / df
    idx_min = int(numpy.floor(idx - harmonic.mean_radius))
    idx_max = int(numpy.ceil(idx + harmonic.mean_radius))
    fmin = idx_min * df
    fmax = idx_max * df

    spl_chunk = spl[idx_min:idx_max+1]-spl_max
    psqr = 10**(spl_chunk/10)

    if len(psqr) > 0 and  numpy.max(psqr) > 0:
        #idx_f = max(0, int(numpy.floor(idx)))
        #idx_c = min(len(spl), int(numpy.ceil(idx)) + 1)
        #spl_pk = numpy.max(spl[idx_f:idx_c]-spl_max)
        #psqr_pk = 10**(spl_pk/10)
        psqr_pk = numpy.max(psqr)
        #print(f"{psqr_pk:.2e}, {psqr_pk1:.2e}")
        psqr /= psqr_pk
    
    p = plot.Plot(
        xscreen = [0, 4],
        yscreen = [0, 2],
        xworld = [fmin,fmax],
        yworld = spl_range,
        xworld2 = [fmin, fmax],
        yworld2 = [0, 1.05],
    )

    if harmonic.minimum_allowed_frequency < harmonic.maximum_allowed_frequency:
        hbox = [
            max(fmin, harmonic.minimum_allowed_frequency),
            min(fmax, harmonic.maximum_allowed_frequency)
        ]
        if hbox[1] > hbox[0]:
            p.xboxes([hbox], "blue!30!white", opacity=0.3)

    xt = [fmin, harmonic.frequency, fmax]
    xl = [f"{x:.0f} Hz" for x in xt]
    p.xticks(xt, xl, font_size="small")

    n = ""
    if harmonic.state == "success":
        n = "ok"
    elif harmonic.state == "no local maximum":
        n = "no loc. max"
    elif harmonic.state == "below threshold":
        n = "bel. thres."
    elif harmonic.state == "peak to noise ratio too low":
        n = "low pk. to ns."
    elif harmonic.state == "too close to neighbor harmonic":
        n = "cls. nb."

    # show reason
    p.xticks(
         [harmonic.frequency],
         names = [n],
         line_color="blue!50",
         anchor="south",
         font_size="small",
         ypos=1
    )
    
    p.yticks(yticks, ylabels, font_size="small")

    noise = 0
    if harmonic.peak_to_noise_ratio > 0:
        noise = 1 / harmonic.peak_to_noise_ratio
    if noise <= 1:
        p.yticks([noise], names=["noise"], xpos=0, anchor="south west", text_color=1, line_color=1, line_opacity=0.6, font_size="tiny", cs = 1)

    freqs = df * numpy.arange(idx_min, idx_max+1)
    p.line(freqs, psqr, color=1, cs=1)
    p.line(freqs, spl_chunk, color=0)

    if spl_previous is not None:
        spl_prev_chunk = spl_previous[idx_min:idx_max+1]-spl_max
        p.line(freqs, spl_prev_chunk, color=0, style="opacity=0.3")

    p.legend(
        [f"{harmonic.harmonic_number}"],
        position=[p.xmax_screen()-0.1, p.ymax_screen()-0.1],
        anchor="north east",
        style="draw=black, fill=white"
    )
        
    p.outline()

    return p

def plot_harmonics(harmonic_finder, target_frequency, result, previous_result, actual_base_frequency):
    initial_harmonic = harmonic_finder.find_initial_harmonic(target_frequency)

    if initial_harmonic is None:
        harmonics = []
        rating = 0
    else:
        harmonics = harmonic_finder.complete_harmonics(initial_harmonic)
        rating = harmonic_finder.rating(harmonics)

    ############################################################################
    # Prepare spectra and spl and stuff
    ############################################################################
    df = result.df

    spectrum = result.spectrum
    spec_sqr = numpy.abs(spectrum)**2
    max_spec_sqr = numpy.max(spec_sqr)
    if previous_result is None:
        spectrum_prev = None
        spec_sqr_previous = None
    else:
        spectrum_prev = previous_result.spectrum
        spec_sqr_previous = numpy.abs(spectrum_prev)**2
        max_spec_sqr = max(max_spec_sqr, numpy.max(spec_sqr_previous))

    min_allowed_spec_sqr = max_spec_sqr / 1e16
    spec_sqr_to_spl = lambda ssqr : 10 * numpy.log10(numpy.maximum(ssqr, min_allowed_spec_sqr))
    spl = spec_sqr_to_spl(spec_sqr)
    spl_previous = None if spec_sqr_previous is None else spec_sqr_to_spl(spec_sqr_previous)

    ############################################################################
    # Collect info for plotting harmonics itself
    ############################################################################
    harmonic_lines = {
        "success": HarmonicLine(),
        "no local maximum": HarmonicLine(),
        "below threshold":  HarmonicLine(),
        "peak to noise ratio too low": HarmonicLine(),
        "too close to neighboring harmonic": HarmonicLine()
    }
    freqs = []
    harmonic_names = []
    harmonic_boxes = []

    for h in harmonics:
        harmonic_lines[h.state].add(
            h.frequency,
            spl[h.spectrum_index]
        )
        freqs.append(h.frequency)
        n = ""
        if h.state == "no local maximum":
            n = "n"
        elif h.state == "below threshold":
            n = "b"
        elif h.state == "peak to noise ratio too low":
            n = "p"
        harmonic_names.append(n)

        if h.minimum_allowed_frequency < h.maximum_allowed_frequency:
            harmonic_boxes.append([
                h.minimum_allowed_frequency,
                h.maximum_allowed_frequency
            ])

    num_success = 0
    for h in harmonics:
        if h.state == "success":
            num_success += 1

    mark_color = "blue!70!white"
    if len(harmonics) == 0:
        fmax = min(20 * target_frequency, df * len(spectrum))
    else:
        fmax = 10 * df
        for h in harmonics:
            fmax = min(1.1 * h.predicted_frequency, df * len(spectrum))

    limit_index = int(numpy.ceil(fmax / df))

    spl_max = numpy.max(spl[:limit_index])
    spl_min = numpy.min(spl[:limit_index])

    if spl_previous is not None:
        spl_max = max(spl_max, numpy.max(spl_previous[:limit_index]))
        spl_min = min(spl_min, numpy.min(spl_previous[:limit_index]))

    dspl = spl_max - spl_min
    spl_range = [spl_min - spl_max, 0.05 * dspl]
    plot_spec = plot.Plot(
        xscreen = [0, 12],
        yscreen = [0, 2],
        xworld = [0,fmax],
        yworld = spl_range
    )

    plot_info = plot.Plot(
        xscreen=[0, 4],
        yscreen=[0, 2],
        xworld=[0,4],
        yworld=[0, 2],
    )

    hbox_filtered = []
    for hb in harmonic_boxes:
        if hb[0] < fmax:
            hbox_filtered.append(
                [max(hb[0], 0), min(hb[1], fmax)]
            )
    
    if len(hbox_filtered) > 0:
        plot_spec.xboxes(hbox_filtered, "blue!30!white", opacity=0.3)
    
    xticks, xlabels = get_xticks(fmax)
    plot_spec.xticks(xticks, xlabels, font_size="small")

    yticks, ylabels = get_yticks(spl_min-spl_max, 0)
    plot_spec.yticks(yticks, ylabels, font_size="small")

    # show target frequency
    plot_spec.xticks(
        [actual_base_frequency],
        [],
        #[f"{snippet.frequency:.1f} Hz"],
        fill_color=mark_color,
        text_color="white",
        line_color=mark_color,
        ypos=1,
        anchor="south",
        font_size="small"
    )

    if len(harmonics) > 0:
        # show reason
        plot_spec.xticks(
            freqs,
            names=harmonic_names,
            line_color="blue!50",
            anchor="south",
            font_size="small",
            ypos=1
        )

    # main spectrum line
    plot_spec.line(df * numpy.arange(limit_index), spl[:limit_index]-spl_max, color=0)

    # previous spectrum line (if available)
    if spl_previous is not None:
        plot_spec.line(df * numpy.arange(limit_index), spl_previous[:limit_index]-spl_max, color=0, style="opacity=0.3")

    # found harmonics
    if len(harmonics) > 0:
        plot_spec.points(
            harmonic_lines["success"].frequency,
            harmonic_lines["success"].spl - spl_max,
            color=1,
            size=0.5,
            style=""
        )
    plot_spec.outline()

    plot_info.legend(
        entries = [
            f"$f = {actual_base_frequency:.1f}$ Hz",
            f"$f_h = {target_frequency:.1f}$ Hz",
            f"n = {num_success}",
            f"r = {rating:.2f}"
        ],
        position = [0,1],
        anchor = "west"
    )
    plot_info.outline()

    plots =  [plot_info, plot_spec]

    for h in harmonics:
        plots.append(
            plot_closeup(spl_range, yticks, ylabels, spl, spl_previous, spl_max, df, h)
        )
    return plots

def prepare_data_from_pitch_detector(snippet, overlap, chunk_index, factory):
    samplerate = snippet.get_samplerate()
    detector = factory(snippet.samplerate)
    chunk_gen = pitchfinder.ChunkGenerator(snippet.get())
    drop = round(detector.chunk_size() * (1 - overlap))

    detection_result_previous = None
    detection_result = None

    for ichunk in range(chunk_index + 1):
        sample_index, chunk = chunk_gen.obtain(detector.chunk_size(), drop)
        detection_result_previous = detection_result
        detection_result = detector.detect(chunk, sample_index, detection_result_previous)
        
        if len(chunk) != detector.chunk_size():
            break

    harmonic_finder = detector.create_harmonic_finder(
        detection_result, detection_result_previous
    )
    return harmonic_finder, detection_result, detection_result_previous, detector.harmonic_finder_paras
        
def plot_for_different_base_frequencies(texfilename, snippet, overlap, chunk_index, factory):
    harmonic_finder, detection_result, detection_result_previous, harmonic_finder_paras = prepare_data_from_pitch_detector(snippet, overlap, chunk_index, factory)
    probable_base_freq = detection_result.harmonics_finding_frequency
    plots = []
    harmonic_check_range = harmonic_finder_paras.harmonic_check_range
    hc_min = harmonic_check_range[0]
    hc_max = harmonic_check_range[1]
    print("#######################")
    print("START PLOTTING")
    print("#######################")
    for b in range(hc_min, hc_max + 1):
        target_frequency = probable_base_freq / (1 - b) if b < 0 else probable_base_freq * (1 + b)
        # print(f"Plotting for target frequency {target_frequency} Hz")
        ps = plot_harmonics(
            harmonic_finder,
            target_frequency,
            detection_result,
            detection_result_previous,
            snippet.frequency
        )

        plots.append(ps)

    plot.plot_many(
        texfilename,
        plots,
        row_spacing_cm=1,
        column_spacing_cm=1.5
    )

    
def main():
    index = 1
    snippet1 = snippet_database.snippets[index]
    print(f"Target frequency: {snippet1.frequency} Hz")
    plot_for_different_base_frequencies(
        "plots/harmonic_1.tex",
        snippet = snippet1,
        chunk_index = 2,
        chunk_size = 1 * 4096,
        overlap = 0.5
    )

    #snippet2 = sine_waves.SineWave(
    #    base_frequency=34,
    #    harmonics=[0.2, 0.7, 0.1, 0.3, 0,0.7, 0.1],
    #    signal_duration=1,
    #    samplerate=44100,
    #    random_phase=3.1
    #)
    ##snippet.show()
    #

if __name__ == "__main__":

    main()

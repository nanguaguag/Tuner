import pitchfinder
import plot
import numpy

class InfoBoxContent:
    def __init__(self):
        self.detected_frequencies = []
        self.colors = []

    def add_solution(self, frequency, color):
        self.detected_frequencies.append(f"{frequency:.1f} Hz")
        self.colors.append(color)

def prepare_time_plot(target_frequency, chunk_size, dt, mark_color, ichunk):
    period = 1 / target_frequency
    tmax = min(10 * period, chunk_size * dt)

    fmin = 1 / tmax
    if fmin < 6:
        freqs = [100, 25, 15, 10, 7, 6]
    elif fmin < 20:
        freqs = [200, 50, 30, 20, 15, 12, 9, 6]
    elif fmin < 40:
        freqs = [500, 100, 60, 40, 30, 20]
    elif fmin < 80:
        freqs = [1000, 300, 150, 100, 75, 60]
    elif fmin < 150:
        freqs = [2000, 500, 300, 200, 150, 120, 90]
    elif fmin < 300:
        freqs = [5000, 1000, 500, 350, 250, 160]
    elif fmin < 1000:
        freqs = [10000, 2000, 1000, 700, 500, 320]
    else:
        freqs = []# 15, 20, 30, 50, 200]

    plot_time = plot.Plot(
        xscreen=[0, 12],
        yscreen=[0, 2],
        xworld=[0,tmax],
        yworld=[-1.05, 1.05]
    )

    tshifts = []
    labels = []
    for f in freqs:
        if 1 / f < tmax:
            tshifts.append(1 / f)
            labels.append(f"{f} Hz")
    plot_time.xticks(
        tshifts,
        labels,
        font_size="small"
    )
    plot_time.yticks(
        [-1, -0.5,0,0.5,1],
        ["-1", "-0.5", "0", "0.5", "1"],
        font_size="small"
    )
    plot_time.xticks(
        [1 / target_frequency],
        [f"{target_frequency:.1f} Hz"],
        fill_color=mark_color,
        text_color="white",
        line_color=mark_color,
        ypos=1,
        anchor="south",
        font_size="small"
    )
    plot_time.legend(
        [f"{ichunk+1}"],
        position=[plot_time.xmax_screen()-0.1, plot_time.ymax_screen()-0.1],
        anchor = "north east",
        style="draw=black, fill=white"
    )
    return plot_time

    
def prepare_spectrum_plot(target_frequency, fmax, spl_min, spl_max, mark_color):
    dspl = spl_max - spl_min
    plot_spec = plot.Plot(
        xscreen=[0, 12],
        yscreen=[0, 2],
        xworld=[0,fmax],
        yworld=[spl_min - spl_max, 0.05 * dspl]
    )

    xstep = 10
    if fmax < 100:
        xstep = 20
    elif fmax < 500:
        xstep = 100
    elif fmax < 1000:
        xstep = 200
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
    plot_spec.xticks(xticks, xlabels, font_size="small")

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

    plot_spec.yticks(yticks, ylabels, font_size="small")

    plot_spec.xticks(
        [target_frequency],
        [f"{target_frequency:.1f} Hz"],
        fill_color=mark_color,
        text_color="white",
        line_color=mark_color,
        ypos=1,
        anchor="south",
        font_size="small"
    )
    return plot_spec

def prepare_autocorrelation_plot(target_frequency, dtmax, mark_color):
    xmax = min(dtmax, 15 / target_frequency)
    fmin = 1 / xmax
    if fmin < 6:
        freqs = [100, 25, 15, 10, 7, 6]
    elif fmin < 20:
        freqs = [200, 50, 30, 20, 15, 12, 9, 6]
    elif fmin < 40:
        freqs = [500, 100, 60, 40, 30, 20]
    elif fmin < 80:
        freqs = [1000, 300, 150, 100, 75, 60]
    elif fmin < 150:
        freqs = [2000, 500, 300, 200, 150, 120, 90]
    elif fmin < 300:
        freqs = [5000, 1000, 500, 350, 250, 160]
    elif fmin < 1000:
        freqs = [10000, 2000, 1000, 700, 500, 320]
    else:
        freqs = []# 15, 20, 30, 50, 200]
    # print(freqs)

    plot_autocorr = plot.Plot(
        xscreen=[0, 12],
        yscreen=[0, 2],
        xworld=[0,xmax],
        yworld=[-1,1]
    )
    tshifts = []
    labels = []
    for f in freqs:
        if 1 / f < xmax:
            tshifts.append(1 / f)
            labels.append(f"{f} Hz")
    plot_autocorr.xticks(
        tshifts,
        labels,
        font_size="small"
    )
    plot_autocorr.yticks(
        [-1, -0.5,0,0.5,1],
        ["-1", "-0.5", "0", "0.5", "1"],
        font_size="small"
    )
    plot_autocorr.xticks(
        [1 / target_frequency],
        [f"{target_frequency:.1f} Hz"],
        fill_color=mark_color,
        text_color="white",
        line_color=mark_color,
        ypos=1,
        anchor="south",
        font_size="small"
    )
    return plot_autocorr

def prepare_info_box():
    infobox = plot.Plot(
        xscreen=[0, 3],
        yscreen=[0, 2],
        xworld=[0,5],
        yworld=[0,2]
    )

    return infobox

def array_key(array):
    return (len(array), numpy.sum(array), numpy.sum(array**2))

def plot_snippet_chunks(snippet, overlap, factories, texfilename):
    samplerate = snippet.get_samplerate()
    plots = []
    infobox_contents = []
    mark_color = "blue!70!white"

    autocorr_keys = []
    spec_keys = []
    for ifactory, factory in enumerate(factories):
        detector = factory(snippet.samplerate)
        chunk_gen = pitchfinder.ChunkGenerator(snippet.get())
        drop = round(detector.chunk_size() * (1 - overlap))

        detection_result = None

        dtmax = detector.chunk_size() / samplerate
        # dt = 1 / samplerate
        # df = 1 / dtmax

        sample_index, chunk = chunk_gen.obtain(detector.chunk_size(), drop)

        ichunk = 0
        
        while len(chunk) == detector.chunk_size():
            detection_result = detector.detect(chunk, sample_index, detection_result)
            dt = detection_result.dt
            df = detection_result.df
            spec = detection_result.spectrum
            autocorr = detection_result.autocorrelation
            
            ak = array_key(autocorr)
            sk = array_key(numpy.abs(spec))
            if ichunk >= len(autocorr_keys):
                autocorr_keys.append(set())
            if ichunk >= len(spec_keys):
                spec_keys.append(set())

            # only plot if autocorrelation changes
            do_plot_autocorr = False
            if ak not in autocorr_keys[ichunk]:
                do_plot_autocorr = True
                autocorr_keys[ichunk].add(ak)
                
            do_plot_spec = False
            if sk not in spec_keys[ichunk]:
                do_plot_spec = True
                spec_keys[ichunk].add(ak)

            if ichunk >= len(plots):
                plots.append([])
            plot_row = plots[ichunk]

            target_frequency = snippet.frequency if snippet.frequency > 0 else detection_result.frequency
            
            ####################################################################
            # Plot time
            ####################################################################
            if len(plot_row) == 0:
                plot_row.append(
                    prepare_time_plot(
                        target_frequency=target_frequency,
                        chunk_size=len(chunk),
                        dt=dt,
                        mark_color=mark_color,
                        ichunk = ichunk
                    )
                )
                plot_time = plot_row[0]

                limit_index = int(numpy.ceil(plot_time.xmax() / dt) + 1)
                chunk_reduced = chunk[:min(limit_index, len(chunk))]
                sample_max = max(-numpy.min(chunk_reduced), numpy.max(chunk_reduced))
                chunk_reduced /= sample_max
                plot_time.line(
                    dt * numpy.arange(len(chunk_reduced)),
                    chunk_reduced,
                    color=ifactory
                )

            # plot detected frequency
            if detection_result.frequency != 0 and  1 / detection_result.frequency <= plot_time.xmax():
                plot_time = plot_row[0]
                plot_time.xticks(
                    xs = [1 / detection_result.frequency],
                    names = [f"{ifactory+1}"],
                    line_color = ifactory,
                    ypos = 0,
                    anchor = "south",
                    font_size = "scriptsize",
                    text_color = "white",
                    fill_color = ifactory
                )
                
            ####################################################################
            # Plot spectrum
            ####################################################################
            if len(plot_row) < 2:
                fmax = min(df * len(spec), 20 * target_frequency)
            
            limit_index = int(numpy.ceil(fmax / df))
            spec_sqr = numpy.abs(spec[:limit_index])**2
            max_spec_sqr = numpy.max(spec_sqr)
            min_allowed_spec_sqr = max_spec_sqr / 1e16
            spl = 10 * numpy.log10(numpy.maximum(spec_sqr, min_allowed_spec_sqr))
            spl_max = numpy.max(spl)
            
            if len(plot_row) < 2:
                plot_row.append(
                    prepare_spectrum_plot(
                        target_frequency = target_frequency,
                        fmax = fmax,
                        spl_min = numpy.min(spl) - spl_max,
                        spl_max = 0,
                        mark_color = mark_color
                    )
                )

            plot_spec = plot_row[1]
            
            if do_plot_spec:
                plot_spec.line(df * numpy.arange(len(spl)), spl-spl_max, color=ifactory)
            
            if detection_result.frequency <= fmax:
                plot_spec.xticks(
                    xs = [detection_result.frequency],
                    names = [f"{ifactory+1}"],
                    line_color=ifactory,
                    ypos = 0,
                    anchor = "south",
                    font_size = "scriptsize",
                    text_color = "white",
                    fill_color = ifactory
                )

            ####################################################################
            # Plot autocorrelation
            ####################################################################
            if len(plot_row) < 3:
                plot_row.append(
                    prepare_autocorrelation_plot(
                        target_frequency = target_frequency,
                        dtmax = dtmax,
                        mark_color = mark_color
                    )
                )
                
            plot_autocorr = plot_row[2]

            limit_index = int(numpy.ceil(plot_autocorr.xmax() / dt) + 1)
            autocorr = autocorr[:min(limit_index, len(autocorr))]

            # plot line
            if do_plot_autocorr:
                plot_autocorr.line(dt * numpy.arange(len(autocorr)), autocorr, color=ifactory)

            # plot detected frequency
            if detection_result.frequency > 0 and 1 / detection_result.frequency <= plot_autocorr.xmax():
                plot_autocorr.xticks(
                    xs = [1 / detection_result.frequency],
                    names = [f"{ifactory+1}"],
                    line_color = ifactory,
                    ypos = 0,
                    anchor = "south",
                    font_size = "scriptsize",
                    text_color = "white",
                    fill_color = ifactory
                )

            ####################################################################
            # Infobox
            ####################################################################
            if len(plot_row) < 4:
                plot_row.append(prepare_info_box())
                infobox_contents.append(InfoBoxContent())

            infobox = infobox_contents[ichunk]
            infobox.add_solution(detection_result.frequency, ifactory)

            sample_index, chunk = chunk_gen.obtain(detector.chunk_size(), drop)
            ichunk += 1

    for ichunk, ib in enumerate(infobox_contents):
        p = plots[ichunk][3]
        p.legend(
            ib.detected_frequencies,
            ib.colors,
            position=[
                p.xmin_screen(),
                0.5 * (p.ymin_screen() + p.ymax_screen())
            ],
            anchor="west"
        )

    for pr in plots:
        for p in pr:
            p.outline()
        
    plot.plot_many(
        texfilename,
        plots,
        row_spacing_cm=1,
        column_spacing_cm=1.5,
    )

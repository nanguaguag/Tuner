from snippet import Snippet

import argparse

folder = "../../PitchDetection/samples/"
snippets = [
    Snippet(folder + "bass-b0_f31Hz_n01.wav", 35000, 80000), #0
    Snippet(folder + "bass-e1_f41Hz_n01.wav", 1000, 42000), #1
    Snippet(folder + "bass-a1_f55Hz_n01.wav", 18000, 80000), #2
    Snippet(folder + "bass-a1_f55Hz_n02.wav", 29000, 80000), #3
    Snippet(folder + "bass-g2_f98Hz_n01.wav", 10000, 80000), #4
    Snippet(folder + "sine_f40Hz_n01.wav"), #5
    Snippet(folder + "sine_f440Hz_n01.wav"), #6
    Snippet(folder + "sine_f1720Hz_n01.wav"), #7
    Snippet(folder + "sine_f10000Hz_n01.wav"), #8
    Snippet(folder + "guitar-a2_f110Hz_n01.wav", 0, 80000), #9
    Snippet(folder + "guitar-b3_f247Hz_n01.wav", 0, 85000), #10
    Snippet(folder + "guitar-e2_f82Hz_n01.wav"), #11
    Snippet(folder + "guitar-e4_f330Hz_n01.wav", 23000, 80000), #12
    Snippet(folder + "guitar-e4_f330Hz_n02.wav"), #13
    Snippet(folder + "guitar-d3_f147Hz_n01.wav", 0, 80000), #14
    Snippet(folder + "guitar-d3_f147Hz_n02.wav", 0, 80000), #15
    Snippet(folder + "guitar-g3_f196Hz_n01.wav", 0, 82000), #16
    Snippet(folder + "guitar-g3_f196Hz_n02.wav", 0, 130000), #17
    Snippet(folder + "guitar-noisy-b3_f247Hz_n01.wav", 0, 83000), #18
    Snippet(folder + "guitar-noisy-e4_f330Hz_n01.wav"), #19
    Snippet(folder + "guitar-quiet-e2_f82Hz_n01.wav", 0, 83000), #20
    Snippet(folder + "piano-a0_f27Hz_n01.wav", 94100), #21
    Snippet(folder + "piano-a1_f55Hz_n01.wav", 78000, 170000), #22
    Snippet(folder + "piano-a2_f110Hz_n01.wav", 96000, 170000), #23
    Snippet(folder + "piano-a3_f221Hz_n01.wav", 77000), #24
    Snippet(folder + "piano-a4_f442Hz_n01.wav", 74000, 170000), #25
    Snippet(folder + "piano-a5_f884Hz_n01.wav", 78500, 170000), #26
    Snippet(folder + "piano-a6_f1780Hz_n01.wav", 87500, 165000), #27
    Snippet(folder + "piano-a7_f3600Hz_n01.wav", 98000, 128500), #28
    Snippet(folder + "environment-quiet_n01.wav"), #29
    Snippet(folder + "environment-loud_n01.wav"), #30
    Snippet(folder + "environment_n01.wav"), #31
    Snippet(folder + "spanish-guitar-g3_f196Hz_n01.wav", 118000, 218300), #32
    Snippet(folder + "spanish-guitar-e2_f82Hz_n01.wav", 105000), #33
    Snippet(folder + "spanish-guitar-a2_f110Hz_n01.wav", 118300), #34
    Snippet(folder + "spanish-guitar-e4_f330Hz_n01.wav", 155000), #35
    Snippet(folder + "spanish-guitar-d3_f147Hz_n01.wav", 61000, 142000), #36
    Snippet(folder + "violin-a4_f440Hz_n01.wav", 4000, 150000), # 37
    Snippet(folder + "violin-d4_f293Hz_n01.wav", 30000, 180000), # 38
    Snippet(folder + "violin-e5_f659Hz_n01.wav", 75000, 143000), # 39
    Snippet(folder + "violin-g3_f195Hz_n01.wav", 55000, 178000), # 40
    Snippet(folder + "ukulele-a4_f440Hz_n01.wav", 58000, 120000), # 41
    Snippet(folder + "ukulele-c4_f262Hz_n01.wav", 16000, 130000), # 42
    Snippet(folder + "ukulele-e4_f330Hz_n01.wav", 35000, 130000), # 42
    Snippet(folder + "ukulele-g4_f392Hz_n01.wav", 26000, 90000), # 43
    Snippet(folder + "tuning-fork-a4_f440Hz_n01.wav", 0, 130000), # 44
]

def plot_many_snippets():
    import matplotlib.pyplot as plt
    import numpy

    #snippets_to_plot = [20, 26, 29, 30, 0]
    snippets_to_plot = [38]

    fig = plt.figure()
    ax = fig.add_subplot(111)
    num_values = 4 * 2048
    start_offset = 0
    
    for s in snippets_to_plot:
        snippet = snippets[s]
        time_series = snippet.get(num_values, start_offset)
        samplerate = snippet.get_samplerate()
        dt = 1.0 / samplerate
        ax.plot(numpy.arange(0, len(time_series)) * dt, time_series, label=snippet.name)
    ax.legend()
    plt.show()

def plot_single_snippet(index):
    snippet = snippets[index]
    snippet.show()
    
if __name__ == "__main__":
    p = argparse.ArgumentParser("Plot snippet")
    p.add_argument('index', type=int)
    args = p.parse_args()
    plot_single_snippet(args.index)
    # plot_many_snippets()

# dubify host tests. Run from the repository root:  make -C tests/dubify
# Everything here runs on a computer; none of it needs an FM-1 or the JieLi toolchain.
ROOT = ../..
OUT = $(ROOT)/build/dubify
INC = -I$(ROOT)/web/engine -I$(ROOT)/web/synth -I$(ROOT)/third_party/synth -I$(ROOT)/sdk/include -I$(ROOT)/app/synth -I$(ROOT)/app
# this branch builds the techno machine; the desk's own tests build the desk (DUBIFY_TECHNO=0)
TECHNOFLAGS = -O2 -std=gnu11 -w -DFM1_HOST_TEST -DFM1_OPEN_WEB $(INC)
SIMFLAGS = $(TECHNOFLAGS) -DDUBIFY_TECHNO=0
APP = $(shell find $(ROOT)/web/engine $(ROOT)/web/synth $(ROOT)/third_party/synth $(ROOT)/app -name '*.c' -not -path '$(ROOT)/app/board/*' -not -name Simulator.c)
CORE = $(ROOT)/app/dubify/dub.c $(ROOT)/app/dubify/dub_setup.c

all: divisions core path clean studios lights bench start techno techno-start show

$(OUT):
	mkdir -p $(OUT)
# every division says why its divisor cannot be zero (the FM-1 stops on a division by zero)
divisions:
	cd $(ROOT) && python3 tests/dubify/divisions.py
# the sound core alone: 42 measurements
core: | $(OUT)
	$(CC) -O2 -std=gnu11 -Wall -Wextra -I$(ROOT)/app $(CORE) core_tests.c fptrap.c -lm -o $(OUT)/core_tests
	$(OUT)/core_tests
# the whole firmware app in the official simulator, played by a script: sound and pictures
show: | $(OUT)
	$(CC) $(SIMFLAGS) -Dfm1_bluetooth_audio_read=sim_no_phone -Dfm1_bluetooth_get_status=sim_no_status -c $(ROOT)/web/engine/Simulator.c -o $(OUT)/Simulator.o
	$(CC) $(SIMFLAGS) $(APP) $(OUT)/Simulator.o sim.c fptrap.c -lm -o $(OUT)/sim
	$(OUT)/sim $(OUT)/frames.rgb $(OUT)/sound.wav
# the CLEAN switch, in the simulator
clean: | $(OUT)
	$(CC) $(SIMFLAGS) -c $(ROOT)/web/engine/Simulator.c -o $(OUT)/Simulator_plain.o
	$(CC) $(SIMFLAGS) $(APP) $(OUT)/Simulator_plain.o clean.c fptrap.c -lm -o $(OUT)/clean
	$(OUT)/clean
# the way of the music from the phone to the output, in the simulator
path: | $(OUT)
	$(CC) $(SIMFLAGS) -Dfm1_bluetooth_audio_read=sim_no_phone -Dfm1_bluetooth_get_status=sim_no_status -c $(ROOT)/web/engine/Simulator.c -o $(OUT)/Simulator.o
	$(CC) $(SIMFLAGS) $(APP) $(OUT)/Simulator.o path.c fptrap.c -lm -o $(OUT)/path
	$(OUT)/path
# the sixteen studios, in the simulator
studios: | $(OUT)
	$(CC) $(SIMFLAGS) -c $(ROOT)/web/engine/Simulator.c -o $(OUT)/Simulator_plain.o
	$(CC) $(SIMFLAGS) $(APP) $(OUT)/Simulator_plain.o studios.c fptrap.c -lm -o $(OUT)/studios
	$(OUT)/studios
# the lights, in the simulator
lights: | $(OUT)
	$(CC) $(SIMFLAGS) -c $(ROOT)/web/engine/Simulator.c -o $(OUT)/Simulator_plain.o
	$(CC) $(SIMFLAGS) $(APP) $(OUT)/Simulator_plain.o lights.c fptrap.c -lm -o $(OUT)/lights
	$(OUT)/lights
# a bench build: nothing starts by itself, every part on command
bench: | $(OUT)
	$(CC) $(SIMFLAGS) -DDUBIFY_BENCH_TEST=1 -c $(ROOT)/web/engine/Simulator.c -o $(OUT)/Simulator_bench.o
	$(CC) $(SIMFLAGS) -DDUBIFY_BENCH_TEST=1 $(APP) $(OUT)/Simulator_bench.o bench.c fptrap.c -lm -o $(OUT)/bench
	$(OUT)/bench
# how a release starts: by itself, in parts; not at all with REC held at power-on
start: | $(OUT)
	$(CC) $(SIMFLAGS) -DDUBIFY_BENCH_TEST=2 -c $(ROOT)/web/engine/Simulator.c -o $(OUT)/Simulator_start.o
	$(CC) $(SIMFLAGS) -DDUBIFY_BENCH_TEST=2 $(APP) $(OUT)/Simulator_start.o start.c fptrap.c -lm -o $(OUT)/start
	$(OUT)/start
# the techno machine: rooms, tracks, the lead, AUTO, in the simulator
techno: | $(OUT)
	$(CC) $(TECHNOFLAGS) -c $(ROOT)/web/engine/Simulator.c -o $(OUT)/Simulator_techno.o
	$(CC) $(TECHNOFLAGS) $(APP) $(OUT)/Simulator_techno.o techno.c fptrap.c -lm -o $(OUT)/techno
	$(OUT)/techno
# the techno machine starts in parts like the desk, and not at all with REC held at power-on
techno-start: | $(OUT)
	$(CC) $(TECHNOFLAGS) -DDUBIFY_BENCH_TEST=2 -c $(ROOT)/web/engine/Simulator.c -o $(OUT)/Simulator_tstart.o
	$(CC) $(TECHNOFLAGS) -DDUBIFY_BENCH_TEST=2 $(APP) $(OUT)/Simulator_tstart.o start.c fptrap.c -lm -o $(OUT)/techno-start
	$(OUT)/techno-start
# every room, half a minute each, as sound: usage  make -C tests/dubify rooms
rooms: | $(OUT)
	$(CC) $(TECHNOFLAGS) -c $(ROOT)/web/engine/Simulator.c -o $(OUT)/Simulator_techno.o
	$(CC) $(TECHNOFLAGS) $(APP) $(OUT)/Simulator_techno.o rooms.c fptrap.c -lm -o $(OUT)/rooms
	$(OUT)/rooms $(OUT)/rooms.wav $(OUT)/rooms.rgb
# needs ffmpeg
film: show
	ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb24 -s 240x240 -r 20 -i $(OUT)/frames.rgb -i $(OUT)/sound.wav \
	  -vf scale=720:720:flags=neighbor -c:v libx264 -pix_fmt yuv420p -b:v 3000k -c:a aac -b:a 192k -shortest $(OUT)/dubify.mp4
.PHONY: all divisions core path clean studios lights bench start techno techno-start rooms show film

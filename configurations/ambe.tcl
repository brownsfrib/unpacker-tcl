# 3/10/26
# Tree handling is completed
# Last things we have to do:
#	- Get data with scalars and update tree readout
# 	- Work on supporting V2470 waveform capturing
#	- Other modules we need to include? 

unpacker create lana

set runTest [list 19 20 21]
lana input stagearea "/projects/hira/sam/unpacker-26/unpacker-tcl/rawdata/ambe"
lana input add runs $runTest

lana stack module v2740 V2740 -recordsamples 64 -nsPerSample 8

lana tree create digi
digi config \
    -title "AmBe source test" \
    -description "run=%RUN%" \
    -outdir "/projects/hira/sam/unpacker-26/unpacker-tcl/output/ambe"

# Keep depth = number of channels in the V2740
# Writes out number of hits, which channel got hit, timestamp, energy, and waveform
digi wavebranch v2740 -name Wave -nsamples 64 -depth 64 -default -1e2

digi add $runTest


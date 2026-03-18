# 3/10/26
# Tree handling is completed
# Last things we have to do:
#	- Get data with scalars and update tree readout
# 	- Work on supporting V2470 waveform capturing
#	- Other modules we need to include? 

unpacker create lana

set runTest [list 4]
lana input stagearea "/projects/hira/sam/unpacker-26/dataTest/rawData/lana"
lana input add runs $runTest

lana stack module v2740 V2740 -recordsamples 64 -nsPerSample 8

lana tree create digi
digi config \
    -title "60Co scan data" \
    -description "scalerA=%scalerA% scalerB=%scalerB% run=%RUN%" \
    -outdir "/projects/hira/sam/unpacker-26/dataTest/output/lana"

# Keep depth = number of channels in the V2740
# Writes out number of hits, which channel got hit, timestamp, energy, and waveform
digi wavebranch v2740 -name lanaDigi -nsamples 64 -depth 64 -default -1e2

digi add $runTest


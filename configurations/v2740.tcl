# 3/10/26
# Tree handling is completed
# Last things we have to do:
#	- Get data with scalars and update tree readout
# 	- Work on supporting V2470 waveform capturing
#	- Other modules we need to include? 

unpacker create lana

lana input stagearea "/projects/hira/sam/unpacker-26/dataTest/rawData/lana"
lana input add runs {4}

lana stack module v2740 V2740 -recordsamples 64 -nsPerSample 8

lana tree create digi
digi config \
    -title "60Co scan data" \
    -description "scalerA=%scalerA% scalerB=%scalerB% run=%RUN%" \
    -outdir "/projects/hira/sam/unpacker-26/dataTest/output/lana"

digi wavebranch v2740 -name adc -nchannels 4 -nsamples 64 -default -1e2
digi branch v2740_energy -name energy -channels 4 -default -1e2 
digi branch v2740_timestamp -name timestamp -channels 4 -default -1e2

digi add {4}


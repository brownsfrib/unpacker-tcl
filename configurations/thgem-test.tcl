# 3/10/26
# Tree handling is completed
# Last things we have to do:
#	- Get data with scalars and update tree readout
# 	- Work on supporting V2470 waveform capturing
#	- Other modules we need to include? 

unpacker create thgem

thgem input stagearea "/projects/hira/sam/unpacker-26/dataTest/rawData/thgem"
thgem input add runs {0}

thgem stack module TDC TDC1190 -depth 1 -referenceChannel 2 -nchannels 32

thgem tree create commission
commission config \
    -title "ThGEM commissioning test" \
    -description "scalerA=%scalerA% scalerB=%scalerB% run=%RUN%" \
    -outdir "/projects/hira/sam/unpacker-26/dataTest/output/thgem"

commission branch TDC  -channels 32 -default -1e6

commission add {0}

# Adding detector mapping to channels
#for {set ch 0} {$ch < 32} {incr ch} {
#	set det [expr {$ch + 1}]
#	commission map TDC  $det [list TDC  $ch]
#}


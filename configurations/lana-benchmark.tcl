# 3/10/26
# Tree handling is completed
# Last things we have to do:
#	- Get data with scalars and update tree readout
# 	- Work on supporting V2470 waveform capturing
#	- Other modules we need to include? 

unpacker create lana

#lana input stagearea "/mnt/spirit/analysis/user/browns/Refurbish_LANA_Data/rawdata"
lana input stagearea "/projects/hira/sam/unpacker-26/dataTest/rawData/benchmark-lana"
lana input add runs {15 16 17}

lana stack module cQDC ADCV792 
lana stack module iQDC ADCV792 
lana stack module TDC  TDC1190 -depth 1 -referenceChannel 2 -nchannels 32

lana tree create Co60Scan
Co60Scan config \
    -title "LANA benchmark test" \
    -description "scalerA=%scalerA% scalerB=%scalerB% run=%RUN%" \
    -outdir "/projects/hira/sam/unpacker-26/dataTest/output/benchmark-lana"

Co60Scan branch cQDC -channels 32 -default -1e6 
Co60Scan branch iQDC -channels 32 -default -1e6
Co60Scan branch TDC  -channels 32 -default -1e6

Co60Scan add {15 16 17}

# Adding detector mapping to channels
Co60Scan map PMT1 0 [list cQDC 0]
for {set ch 0} {$ch < 32} {incr ch} {
	set det [expr {$ch + 1}]
	Co60Scan map test $det [list cQDC $ch]
	Co60Scan map iQDC $det [list iQDC $ch]
	Co60Scan map TDC  $det [list TDC  $ch]
}


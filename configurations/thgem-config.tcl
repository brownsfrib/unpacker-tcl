# 3/10/26
# Tree handling is completed
# Last things we have to do:
#	- Get data with scalars and update tree readout
# 	- Work on supporting V2470 waveform capturing
#	- Other modules we need to include? 

unpacker create thgem

# Make sure you don't have trailling '/' in your path
thgem input stagearea "/mnt/rawdata/e23025/complete"
thgem input add runs {10}


# Same setup as your VMUSB stack
# If you change the daqconfig.tcl, you need to change this as well
# The order in which "stack module" is called needs to reflect 
# the "stack config event -modules" call in daqconfig.tcl

thgem stack module TDC TDC1190 -depth 2 -referenceChannel 0 -nchannels 32
thgem stack module ADC ADCV792

thgem tree create rawTree
rawTree config \
    -title "ThGEM raw data" \
    -description "run=%RUN%" \
    -outdir "/mnt/analysis/e23025/unpacked"

rawTree branch TDC -channels 32 -depth 2 -default -1e6
rawTree branch ADC -channels 32 -default -1e6

rawTree add {10}

# Mapping tree to list TDC and ADC channels to detector specific stuff
# TDC Mapping - don't worry about the 0 after the name 
# 	- you need it, it does nothing in this context


rawTree map TDC MasterTrigger  		[list TDC 0] 
rawTree map TDC BR_BOT 			[list TDC 1]
rawTree map TDC BL_BOT  		[list TDC 2]
rawTree map TDC PPAC_ANODE  		[list TDC 3]
rawTree map TDC PPAC_X1 		[list TDC 4] 
rawTree map TDC PPAC_X2 		[list TDC 5] 
rawTree map TDC PPAC_Y1 		[list TDC 6] 
rawTree map TDC PPAC_Y2 		[list TDC 7] 
rawTree map TDC Mon_Top 		[list TDC 8] 
rawTree map TDC Mon_Bot 		[list TDC 9] 
rawTree map TDC Mon_Top_Union_Mon_Bot 	[list TDC 10] 
rawTree map TDC MWPC_DS_Trig 		[list TDC 11] 
rawTree map TDC Left_Right_Trig 	[list TDC 12] 
rawTree map TDC BR_Y1			[list TDC 16]
rawTree map TDC BR_Y2			[list TDC 18]
rawTree map TDC BR_X1			[list TDC 20]
rawTree map TDC BR_X2			[list TDC 22]
rawTree map TDC BL_Y1			[list TDC 24]
rawTree map TDC BL_Y2			[list TDC 26]
rawTree map TDC BL_X1			[list TDC 28]
rawTree map TDC BL_X2			[list TDC 30]

rawTree map ADC BR_BOT			[list ADC 9]
rawTree map ADC BL_BOT			[list ADC 11]
rawTree map ADC Mon_Top			[list ADC 13]
rawTree map ADC Mon_Bot			[list ADC 15]

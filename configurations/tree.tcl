# 3/9/26
# Working with displaying data 


# Creating an unpacker instance!
unpacker create lana

lana input stagearea "/projects/hira/sam/unpacker-2-6-26/dataTest/rawData"
lana input add runs {15}

lana stack config \
	classOrder {ADCV792 ADCV792 TDC1190}

lana stack config \
	className {cQDC iQDC TDC}

lana tree create Co60Scan
Co60Scan config \
    -title "Test tree" \
    -description "scalerA=%scalerA% scalerB=%scalerB% run=%RUN%" \
    -outdir "/projects/hira/sam/unpacker-2-6-26/dataTest/output"

Co60Scan  module cQDC -channels 32 -default -1
Co60Scan  module iQDC -channels 32 -default -1
Co60Scan  module TDC  -channels 32 -default -1

Co60Scan add {15}

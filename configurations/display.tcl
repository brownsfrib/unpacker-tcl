# 3/9/26
# Working with displaying data 


# Creating an unpacker instance!
unpacker create lana

lana input stagearea "/projects/hira/sam/unpacker-26/dataTest/rawData/lana"
lana input add runs {15}

lana stack module cQDC ADCV792
lana stack module iQDC ADCV792
lana stack module TDC  TDC1190 -depth 1 -referenceChannel 2 -nchannels 32


lana display create TH2D cQDCMap
cQDCMap config \
    -xsource {module cQDC channel} \
    -ysource {module cQDC value} \
    -xbins 32 \
    -xrange {-0.5 31.5} \
    -ybins 4096 \
    -yrange {0 4096}
cQDCMap add {15}
cQDCMap draw

lana display create TH1D tdcAll
tdcAll config \
    -source {module TDC value} \
    -bins 4096 \
    -range {-4096 4096}
tdcAll add {15}
tdcAll draw

#lana scaler add eventIndex "eventIndex"
#lana scaler add someTrigger "triggerName"




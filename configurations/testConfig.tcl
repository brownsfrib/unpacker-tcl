# 3/8/26


# Creating an unpacker instance!
unpacker create lana

# Unpackers only run after event files have been saved to disk
# 	- Set the stage area so class unpacker knows where to look for event files
# 	- Add run numbers to a list 
lana input stagearea "/projects/hira/sam/unpacker-2-6-26/dataTest/rawData"
lana input add runs {15}

# unpacker is the main library that we call to here
# "stack" refers to the different modules that are encoded into whatever ringbuffer you're describing
# 	- In a VMUSB sense, the stack refers to the order of the modules in a physics event
# For the LANA evt files we have, the order was cQDC, iQDC, TDC
# The combination of classOrder (which sets the class) and className (sets the name)
# registers a class variable to manager "unpacker"
lana stack config \
	classOrder {ADCV792 ADCV792 TDC1190}

lana stack config \
	className {"cQDC" "iQDC" "TDC"}


# Creates different types of trees
# TDC tree will only hold TDC
# QDC-tree will hold the cQDC and iQDC
# This is an example of how different trees can be created by combining different modules
lana tree create TDCTree
lana tree TDCTree register {"TDC"}
lana tree TDCTree description \
	"A tree that stores TDC data from TDC1190"

lana tree create QDCTree
lana tree QDCTree register {"cQDC" "iQDC"}
lana tree QDCTree description \
	"A tree that stores QDC data from V792 for common and indiviudal QDCs"


# This is for storing scalers
# Scalers are not stored in TTrees - they are written directly to the output file
# Not sure how to do this yet - need a connection to the daqconfig.tcl file used
#lana scaler add eventIndex "eventIndex"
#lana scaler add someTrigger "triggerName"

# This will create the output root file
# Each tree will be stored in the outputFile
# output files will have the same name as the event files

lana output storageArea "/projects/hira/sam/unpacker-2-6-26/dataTest/output"
lana output description {15}

#lana output SAMTEST "./hithere"



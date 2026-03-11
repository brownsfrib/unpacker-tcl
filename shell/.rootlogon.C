//R__LOAD_LIBRARY(/mnt/simulations/hira/Sam/nptool/NPLib/lib/libNPInitialConditions.so)

void _rootlogon() {
	ROOT::Math::MinimizerOptions::SetDefaultMinimizer("Minuit");
	//gStyle->SetPalette(kDeepSea);
	//std::string basePath(gSystem->Getenv("basePath"));
	//std::string libInclude = basePath + "/lib/include";
	//gInterpreter->AddIncludePath(libInclude.c_str());
}

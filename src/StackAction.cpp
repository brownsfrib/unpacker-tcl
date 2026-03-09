#include "../include/StackAction.h"

StackAction::StackAction(UnpackerContext* context) : IOCommand(context){
}

int StackAction::setError(Tcl_Interp* interp, const char* message){
	Tcl_SetResult(interp, (char*)(message), TCL_STATIC);
	return TCL_ERROR;
}

int StackAction::loadList(Tcl_Interp* interp, Tcl_Obj* obj, std::vector<std::string>& target){
	int listCount = 0;
	Tcl_Obj** listV = 0;
	
	if (Tcl_ListObjGetElements(interp, obj, &listCount, &listV) != TCL_OK) {
		return TCL_ERROR;
	}
	
	target.clear();
	for (int i=0; i < listCount; i++){
		target.push_back(Tcl_GetString(listV[i]));
	}
	
	return TCL_OK;
}

int StackAction::Handle(Tcl_Interp* interp, int objc, Tcl_Obj* const objv[]){
	if (objc != 5){
		return setError(interp, "Wrong :/ Use like this: unpacker stack config <key> {list}");
	}
	
	std::string subcmd 	= Tcl_GetString(objv[2]);
	std::string key 	= Tcl_GetString(objv[3]);
	
	if (subcmd != "config"){
		return setError(interp, "stack only supports config");
	}
	
	if (key == "classOrder"){
		return loadList(interp, objv[4], m_context->classOrder);
	}
	
	if (key == "className"){
		return loadList(interp, objv[4], m_context->className);
	}
	
	return setError(interp, "unknown stack config key");
}

const std::vector<std::string>& StackAction::getClassOrder() const{
	return m_context->classOrder;
}

const std::vector<std::string>& StackAction::getClassName() const{
	return m_context->className;
}

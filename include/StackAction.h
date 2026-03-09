#ifndef STACKACTION_H
#define STACKACTION_H

// C++ includes
#include <iostream>
#include <string>
#include <vector>
#include <tcl.h>

// Unpacker specific
#include "IOCommand.h"

class StackAction : public IOCommand{
	public:
		explicit StackAction(UnpackerContext* context);
		int Handle(Tcl_Interp* interp, int objc, Tcl_Obj* const objv[]);
		
		const std::vector<std::string>& getClassOrder() const;
		const std::vector<std::string>& getClassName() const;
		
	private:
		int loadList(Tcl_Interp* interp, Tcl_Obj* obj, std::vector<std::string>& target);

		int setError(Tcl_Interp* interp, const char* message);
};

#endif

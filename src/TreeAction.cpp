#include "../include/TreeAction.h"

#include <sstream>
#include <iomanip>
#include <cstdlib>

#include "TFile.h"
#include "TTree.h"
#include "TNamed.h"
#include "TSystem.h"

TreeAction::TreeAction(UnpackerContext* context) :
    IOCommand(context),
    m_file(0),
    m_tree(0),
    m_activeRun(-1),
    m_activeEvtFile("")
{
}

TreeAction::~TreeAction(){
    endRun();

    for (std::map<std::string, ObjectCmdData*>::iterator it = m_cmdData.begin(); it != m_cmdData.end(); ++it){
        delete it->second;
    }
    m_cmdData.clear();
}

int TreeAction::setError(Tcl_Interp* interp, const char* message){
    Tcl_SetResult(interp, const_cast<char*>(message), TCL_STATIC);
    return TCL_ERROR;
}

int TreeAction::Handle(Tcl_Interp* interp, int objc, Tcl_Obj* const objv[]){
    if (objc < 3){
        return setError(interp, "tree: too few arguments");
    }

    std::string subcmd = Tcl_GetString(objv[2]);
    if (subcmd == "create"){
        return createTree(interp, objc, objv);
    }

    return setError(interp, "tree: unknown subcommand");
}

int TreeAction::createTree(Tcl_Interp* interp, int objc, Tcl_Obj* const objv[]){
    if (objc != 4){
        return setError(interp, "usage: lana tree create name");
    }

    std::string name = Tcl_GetString(objv[3]);

    if (!m_spec.objectName.empty()){
        return setError(interp, "tree: only one tree object supported in this version");
    }

    Tcl_CmdInfo info;
    if (Tcl_GetCommandInfo(interp, name.c_str(), &info)){
        return setError(interp, "tree: Tcl command already exists");
    }

    m_spec.objectName = name;
    m_spec.treeName   = name;

    ObjectCmdData* data = new ObjectCmdData;
    data->self = this;
    data->name = name;
    m_cmdData[name] = data;

    Tcl_CreateObjCommand(interp, name.c_str(), ObjectCmd, (ClientData)data, DeleteObjectCmd);
    return TCL_OK;
}

int TreeAction::ObjectCmd(ClientData clientData, Tcl_Interp* interp, int objc, Tcl_Obj* const objv[]){
    ObjectCmdData* data = (ObjectCmdData*)clientData;
    return data->self->objectCommand(interp, data->name, objc, objv);
}

void TreeAction::DeleteObjectCmd(ClientData clientData){
    (void)clientData;
}

int TreeAction::objectCommand(Tcl_Interp* interp, const std::string& name, int objc, Tcl_Obj* const objv[]){
    if (name != m_spec.objectName){
        return setError(interp, "tree object not found");
    }

    if (objc < 2){
        return setError(interp, "tree object: missing subcommand");
    }

    std::string subcmd = Tcl_GetString(objv[1]);

    if (subcmd == "config"){
        return handleConfig(interp, objc, objv);
    }
    if (subcmd == "module"){
        return handleModule(interp, objc, objv);
    }
    if (subcmd == "add"){
        if (objc != 3) return setError(interp, "usage: name add {runs}");
        return handleAdd(interp, objv[2]);
    }
    if (subcmd == "remove"){
        if (objc != 3) return setError(interp, "usage: name remove {runs}");
        return handleRemove(interp, objv[2]);
    }
    if (subcmd == "clear"){
        return handleClear();
    }

    return setError(interp, "tree object: unknown subcommand");
}

int TreeAction::handleConfig(Tcl_Interp* interp, int objc, Tcl_Obj* const objv[]){
    for (int i = 2; i < objc; i += 2){
        if (i + 1 >= objc){
            return setError(interp, "config: missing value");
        }

        std::string opt = Tcl_GetString(objv[i]);

        if (opt == "-title"){
            m_spec.title = Tcl_GetString(objv[i+1]);
        }
        else if (opt == "-description"){
            m_spec.descriptionTemplate = Tcl_GetString(objv[i+1]);
        }
        else if (opt == "-outdir"){
            m_spec.outDir = Tcl_GetString(objv[i+1]);
        }
        else{
            return setError(interp, "config: unknown option");
        }
    }

    return TCL_OK;
}

int TreeAction::handleModule(Tcl_Interp* interp, int objc, Tcl_Obj* const objv[]){
    if (objc < 3){
        return setError(interp, "usage: name module moduleName ?options?");
    }

    BranchSpec spec;
    spec.moduleName = Tcl_GetString(objv[2]);
    spec.branchName = spec.moduleName;

    for (int i = 3; i < objc; i += 2){
        if (i + 1 >= objc){
            return setError(interp, "module: missing value");
        }

        std::string opt = Tcl_GetString(objv[i]);

        if (opt == "-channels"){
            if (Tcl_GetIntFromObj(interp, objv[i+1], &spec.channels) != TCL_OK) return TCL_ERROR;
        }
        else if (opt == "-default"){
            if (Tcl_GetDoubleFromObj(interp, objv[i+1], &spec.defaultValue) != TCL_OK) return TCL_ERROR;
        }
        else{
            return setError(interp, "module: unknown option");
        }
    }

    for (size_t i = 0; i < m_spec.branches.size(); ++i){
        if (m_spec.branches[i].moduleName == spec.moduleName){
            m_spec.branches[i] = spec;
            return TCL_OK;
        }
    }

    m_spec.branches.push_back(spec);
    return TCL_OK;
}

int TreeAction::handleAdd(Tcl_Interp* interp, Tcl_Obj* listObj){
    return parseRunList(interp, listObj, m_spec.runs, true);
}

int TreeAction::handleRemove(Tcl_Interp* interp, Tcl_Obj* listObj){
    return parseRunList(interp, listObj, m_spec.runs, false);
}

int TreeAction::handleClear(){
    m_spec.runs.clear();
    m_spec.branches.clear();
    m_buffers.clear();
    return TCL_OK;
}

int TreeAction::parseRunList(Tcl_Interp* interp, Tcl_Obj* obj, std::set<int>& runs, bool addMode){
    int count = 0;
    Tcl_Obj** elems = 0;

    if (Tcl_ListObjGetElements(interp, obj, &count, &elems) != TCL_OK) return TCL_ERROR;

    for (int i = 0; i < count; ++i){
        int run = 0;
        if (Tcl_GetIntFromObj(interp, elems[i], &run) != TCL_OK) return TCL_ERROR;
        if (addMode) runs.insert(run);
        else runs.erase(run);
    }

    return TCL_OK;
}

int TreeAction::ensureOutputDirectory(const std::string& path){
    if (path.empty()){
        return TCL_OK;
    }

    void* dirPtr = gSystem->OpenDirectory(path.c_str());
    if (dirPtr){
        gSystem->FreeDirectory(dirPtr);
        return TCL_OK;
    }

    int rc = gSystem->mkdir(path.c_str(), true);
    return (rc == 0) ? TCL_OK : TCL_ERROR;
}

std::string TreeAction::buildOutputFileName(int runNumber) const{
    std::ostringstream out;
    out << m_spec.outDir
        << "/run-"
        << std::setw(4) << std::setfill('0') << runNumber
        << "-"
        << m_spec.objectName
        << ".root";
    return out.str();
}

std::string TreeAction::resolveDescription(int runNumber) const{
    std::string desc = m_spec.descriptionTemplate;

    std::ostringstream runText;
    runText << runNumber;

    size_t pos = std::string::npos;
    while ((pos = desc.find("%RUN%")) != std::string::npos){
        desc.replace(pos, 5, runText.str());
    }

    // Add scaler token replacement here later, for example:
    // %scalerA%, %scalerB%, etc.

    return desc;
}

void TreeAction::resetBuffers(){
    for (size_t i = 0; i < m_spec.branches.size(); ++i){
        const BranchSpec& spec = m_spec.branches[i];
        std::vector<double>& buf = m_buffers[spec.branchName];
        buf.assign(spec.channels, spec.defaultValue);
    }
}

void TreeAction::buildBranches(){
    if (!m_tree) return;

    m_buffers.clear();

    for (size_t i = 0; i < m_spec.branches.size(); ++i){
        const BranchSpec& spec = m_spec.branches[i];
        std::vector<double>& buf = m_buffers[spec.branchName];
        buf.assign(spec.channels, spec.defaultValue);

        std::ostringstream leaf;
        leaf << spec.branchName << "[" << spec.channels << "]/D";

        m_tree->Branch(spec.branchName.c_str(), &buf[0], leaf.str().c_str());
    }
}

int TreeAction::beginRun(int runNumber, const std::string& evtFileName){
    if (!m_spec.runs.empty() && m_spec.runs.find(runNumber) == m_spec.runs.end()){
        return TCL_OK;
    }

    if (ensureOutputDirectory(m_spec.outDir) != TCL_OK){
        return TCL_ERROR;
    }

    m_activeRun = runNumber;
    m_activeEvtFile = evtFileName;

    std::string outName = buildOutputFileName(runNumber);
    m_file = new TFile(outName.c_str(), "RECREATE");
    if (!m_file || m_file->IsZombie()){
        return TCL_ERROR;
    }

    m_tree = new TTree(m_spec.treeName.c_str(), m_spec.title.c_str());
    buildBranches();

    std::string desc = resolveDescription(runNumber);
    TNamed description("description", desc.c_str());
    description.Write();

    TNamed sourceFile("source_evt_file", evtFileName.c_str());
    sourceFile.Write();

    return TCL_OK;
}

int TreeAction::processEvent(const EventData& event){
    if (!m_tree){
        return TCL_OK;
    }

    resetBuffers();

    for (size_t i = 0; i < m_spec.branches.size(); ++i){
        const BranchSpec& spec = m_spec.branches[i];

        if (!event.hasModule(spec.moduleName)){
            continue;
        }

        const std::map<int, int>& data = event.getModuleData(spec.moduleName);
        std::vector<double>& buf = m_buffers[spec.branchName];

        for (std::map<int, int>::const_iterator it = data.begin(); it != data.end(); ++it){
            int ch = it->first;
            int val = it->second;

            if (ch < 0 || ch >= spec.channels){
                continue;
            }

            buf[ch] = (double)val;
        }
    }

    m_tree->Fill();
    return TCL_OK;
}

int TreeAction::endRun(){
    if (m_file){
        m_file->cd();
        if (m_tree){
            m_tree->Write("", TObject::kOverwrite);
        }
        m_file->Close();
        delete m_file;
        m_file = 0;
    }

    m_tree = 0;

    m_buffers.clear();
    m_activeRun = -1;
    m_activeEvtFile = "";

    return TCL_OK;
}

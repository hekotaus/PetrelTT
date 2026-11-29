#pragma once
#include "param/tParamGroup.h"
#include "param/tParam.h"
#include "logger/tLogger.h"
#include "tTestProcedure.h"
#include "tTestProcInfo.h"
#include "tTestSpecs.h"
#include "tTestRunner.h"
#include "tPetrelProjectConfig.h"

#include <map>
#include <qlibrary.h>

struct tProjectState {
    int tmp;
};

class tPetrelProject /*: public QObject*/ {
//    Q_OBJECT
    tLogger& Log;
    bool Changed = false;
    bool IsPlugged = false; // If the dll is connected
    QLibrary PluginLib;
    //tTestSpecs ManualTestSpecs;
    //tTestSpecs AutoTestSpecs = tTestSpecs(Log, (tReport*)(Cfg.ReportTestProc), Cfg);
    //tTestSpecs AutoTestSpecs = tTestSpecs(Log, Cfg);
    //tTestSpecs ServiceTestSpecs;
    QTreeWidgetItem AutoTestTree;
    QTreeWidgetItem ManualTestTree;
    QString CurrentGroupName = "";
    
    std::list<tReport*> LinearReports; // Used for linearisation of the test tree

    //QTreeWidgetItem* ManualTestTree = nullptr;

    tTestSpecs* TestSpecs = nullptr; // points to TPInfo.Specs
    void InitParGrpProjectConfig();
    
    ///void FindPlugins();// return PluginList map<DUTname, filename>
    ///void FindTestProcedures(); // return list of DUTs TestProcList
    void PopulateAutoTestTree();
    void PopulateManualTestTree();
    bool OpenPlugin();
    void ClosePlugin();
    bool LoadTestProcedure();
    void AssignCallbacks();
    void ResetDeviceInfo() { }
    void ColorizeTestTree(QTreeWidgetItem* rootNode);
    void DecolorizeTestTree(QTreeWidgetItem* curNode);
    void BuildReportsList(std::list<tReport*>& repList, tReport* report);

public:
    std::map<QString, QString> PluginList; // <DUTname, fullDllFilename>
    //QStringList TestProcList;
    QStringList DutNameList;
    QStringList SpecVerList;

    tParamGroup* ParGrpProject;

    //tAmlParamSuperGroup ProcessParamsSuperGroup;
    tParamSuperGroup GeneralParamsSuperGroup;
    //tAmlParamSuperGroup UniversalParamsSuperGroup; // Include both Process and General

    tPetrelProjectConfig Cfg;
    tProjectState State;
    //tTestProcedure* TP = nullptr;
    tTestProcInfo TPInfo;
    tTestRunner TestRunner;

    tPetrelProject(tLogger& log);
    
    void RequestSn(QString sn);

    void DiscoverTestProcedures();
    void DiscoverSpecVersions();
    void BuildDirNames();

    void CreateTestProcedure();
    void CloseTestProcedure();
    
    void ReportsClear();
    QTreeWidgetItem* GetAutoTestTree() { return &AutoTestTree; }
    QTreeWidgetItem* GetManualTestTree() { return &ManualTestTree; }
    void ExpandTestTree(QTreeWidgetItem* treeNode, bool expand);
    static QTreeWidgetItem* SearchNode(const QString& SearchText, QTreeWidgetItem* startNode);
    void ColorizeAutoTestTree() { ColorizeTestTree(&AutoTestTree); }

    //void StartTest(const QString& testName);
    void StartAutoTests();
    bool StartManualTest(const QString& testName);
    void RunAutoTests();
    void RunManualTests();
    void StopTests();
    bool InitManualTest();
    //bool InitAutoTest();
    void DoneManualTest();
    void DoneAutoTest();
    
    void SetCurrentGroupName(const QString& groupName);
    QString GetCurrentGroupName() const;

    void SetSerialNumber(QString sn = "");

    template <class T>
    T CallPluginFunction(T typ, const QString& funcName) {
        T res = T();
        typedef T (*tDutNameFunc)();
        tDutNameFunc func = (tDutNameFunc)PluginLib.resolve(funcName.toStdString().c_str());
        if (func != nullptr) {
            res = func();
        }
        return res;
    }

//public slots:
    
};

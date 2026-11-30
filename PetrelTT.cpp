#include "PetrelTT.h"
#include "param/tParam.h"
#include "common/tTickTock.h"
#include "widgets/tParamWidget_QComboBox.h"
#include <algorithm>
#include "tSerialNumberDialog.h"

tPetrelTT::tPetrelTT(QWidget *parent)
    : QMainWindow(parent) {
    Logger.SetLogToQdebug(true);
    Logger.SetDefaultSource("Tester");
    Logger.SetShowSource(false);
    AppConfig.FixHighScale();
    AppConfig.RestoreMainWindow(this);
    //AppConfig.SetMainWindowMinSize(QSize(1600, 600));
    AppConfig.SetMainWindowMinSize(QSize(1000, 600));
    AppConfig.SetVersion("PetrelTT", 2026, 1, 0);
    Project.Cfg.AppName = AppConfig.GetName();
    Project.Cfg.AppVer = AppConfig.GetVersion();
    AppConfig.SetWindowTitle();
    //AppConfig.SetScheme(0);

    Project.ParGrpProject->LoadFromConfig();
    PanDebug = AddSidePanel(new tPanDebug(this, ePanDebugId));

    PanLog = AddSidePanel(new tPanLog(this, ePanLogId));
    connect(&Logger, &tLogger::sigLogString, PanLog, &tPanLog::slotAddLog);
    
    PanTestDialog = AddSidePanel(new tPanTestDialog(this, ePanTestDialogId));

    PanReport = AddSidePanel(new tPanReport(this, ePanReportId, &Logger, Project.Cfg));
    connect(&g_ReportSignaler, &tReportSignaler::sigStatusUpdated, this, &tPetrelTT::slotColorizeTree);

    Logger.LogSystemMessage(CurrentDateTime());
    Logger.LogSystemMessage("Init Test shell...");

    PanTestTree = AddSidePanel(new tPanTestTree(this, ePanTestTreeId/*, &Logger, Project.Cfg*/));

    const int dockWidth = SidePanelWidth + tDock::ScrollBarVWidth + tDock::SpacingH;
    DockLeft = new tDock(this, eDockOrientation::Vertical, dockWidth, "Left");
    DockRight = new tDock(this, eDockOrientation::Vertical, dockWidth, "Right");
    DockCenter = new tDock(this, eDockOrientation::Vertical, -1, "Center");

    DockLeft->SetMargins(QMargins(10, 10, 10, 10));
    DockCenter->SetMargins(QMargins(10, 10, 10, 10));
    DockRight->SetMargins(QMargins(10, 10, 10, 10));

    DockLeft->SetDockScrollSide(eDockScrollSide::None);
    DockCenter->SetDockScrollSide(eDockScrollSide::None);
    DockRight->SetDockScrollSide(eDockScrollSide::None);
    
    PanControl = AddSidePanel(new tPanControl(this, ePanControlId)); //new tPanControl(DockTopLeft, ePanControlId);
    connect(PanControl->btnAutoTest, &QPushButton::clicked, this, &tPetrelTT::slotSetModeAutoTest);
    connect(PanControl->btnManualTest, &QPushButton::clicked, this, &tPetrelTT::slotSetModeManualTest);
    connect(PanControl->btnConfig, &QPushButton::clicked, this, &tPetrelTT::slotSetModeConfig);
    connect(PanControl->btnTestProc, &QPushButton::clicked, this, &tPetrelTT::slotSetModeTestProc);
    connect(PanControl->btnReports, &QPushButton::clicked, this, &tPetrelTT::slotSetModeReports);

    //connect(PanControl->cbDutName, &QComboBox::currentTextChanged, this, &tPetrelTT::slotPopulateTestSpecVersions);
    //connect(PanControl->cbDutName, &QComboBox::currentTextChanged, this, &tPetrelTT::slotDutChanged);
    //connect(PanControl->cbSpecVersion, &QComboBox::currentTextChanged, this, &tPetrelTT::slotSelectSpec);
    connect(PanControl, &tPanControl::sigDutChanged, this, &tPetrelTT::slotDutChanged);
    connect(PanControl, &tPanControl::sigSpecVerChanged, this, &tPetrelTT::slotSpecVerChanged);

    connect(PanControl->btnStart, &QPushButton::clicked, this, &tPetrelTT::slotStartTest);
    connect(PanControl->btnStop, &QPushButton::clicked, this, &tPetrelTT::slotStopTest);
    connect(&Project.TestRunner, &tTestRunner::sigSetProgressBar, PanControl->progTestProgress, &QProgressBar::setValue);

    connect(&PanDebug->btnReloadTP, &QPushButton::clicked, this, &tPetrelTT::slotSpecVerChanged);

    connect(PanTestTree, &tPanTestTree::sigChangeGroupName, this, &tPetrelTT::slotTestGroupChanged);

    connect(&Project.TestRunner, &tTestRunner::sigTestFinished, this, &tPetrelTT::slotTestFinished);

    auto& cfg = Project.Cfg;
    auto pParGrpProj = Project.ParGrpProject;
    pParGrpProj->GetParamByStorage(&cfg.OperatorName)->AssignWidget(new tParamWidget_QComboBox_QString(PanControl->cbOperatorName));
    
    // Do not assign the same widget to another param, as they conflict
    //pParGrpProj->GetParamByStorage(&cfg.OperatorList)->AssignWidget(new tParamWidget_QComboBox_QStringList(PanControl->cbOperatorName));
    DockLeft->Add(PanControl); // to be topleft
    DockLeft->Add(PanTestTree);
    DockLeft->slotScrollV(0);

    DockRight->Add(PanDebug);    
    DockRight->Add(PanLog);

    DockRight->setMaximumWidth(0);// SetVisible(false);

    DockCenter->Add(PanTestDialog);
    DockCenter->Add(PanReport);
    Logger.LogSystemMessage("Test shell initialised");

    PanControl->slotTestProc(); //  switch panel to config mode
    SetState(St::TestProc);
    LoadProjectConfig();
    LoadPanelConfig();
#if 0
    testReport();
#else
    InitTestProcedure();
#endif

    //SetState(St::Config);
}

void tPetrelTT::testReport() {
    auto root = Project.Cfg.ReportCurrent->AddReport("root");
    root->SetShowDetails(true, true);
    root->SetShowDetailsSubtree(true);

    auto r1 = root->AddReport("Test1");
    r1->AddDetails("details and fabric");
    r1->SetDescription("Description test1");
    r1->SetStatus(tTestStatus::Testing);
    tTestResult res1;
    res1.SetValueType(tTestResult::tValueType::Float);
    res1.SetValue(2.4);
    //res1.SetResultComment("Fit something");
    r1->SetResult(res1);
    //r1->SetStatus(tTestStatus::Testing);
    auto r11 = r1->AddReport("Test11");
    r11->AddDetails("details and fabric11");
    r11->SetStatus(tTestStatus::Failed);
    for (int i = 0; i < 20; i++) {
        r11->AddReport(QString("Test-auto11-%1").arg(i))->SetStatus(tTestStatus::Pending);
    }
    auto r12 = r1->AddReport("Test12");
    r12->AddDetails("details and fabric112");
    r12->SetStatus(tTestStatus::Passed);
    auto r121 = r12->AddReport("Test121");
    for (int i = 0; i < 20; i++) {
        r1->AddReport(QString("Test-auto1-%1").arg(i))->SetStatus(tTestStatus::Pending);
    }
    r121->SetStatus(tTestStatus::Passed);
    for (int i = 0; i < 20; i++) {
        r121->AddReport(QString("Test-auto121-%1").arg(i))->SetStatus(tTestStatus::Pending);
    }
    for (int i = 0; i < 20; i++) {
        r121->SetStatus(tTestStatus::Failed);
        r121->SetStatus(tTestStatus::Passed);
    }
    Project.Cfg.ReportCurrent->ExpandSubtree(true);
}

tPetrelTT::~tPetrelTT() {
    PanTestDialog->SetTestDialog(nullptr); // Unuse it before destructing
    //Project.CloseTestProcedure();
    CloseTestProcedure();
}

void tPetrelTT::SetState(St st) { 
    auto oldState = State;
    State = st; 

    switch (State) {
    case St::Init: break;
    case St::Config: PanReport->SetCurrentReport(tReportType::Config); break;
    case St::ManualStopped: 
        PanReport->SetCurrentReport(tReportType::ManualTest); 
        if (oldState != St::ManualRunning) {
            PanTestTree->TreeView.takeTopLevelItem(0);
            PanTestTree->TreeView.insertTopLevelItem(0, Project.GetManualTestTree());
            Project.GetManualTestTree()->setExpanded(true);
            Project.InitManualTest();
            slotTestGroupChanged(""); // Set TestDialog to null
        }
        break;
    case St::ManualRunning: break;
    case St::AutoStopped: 
        PanReport->SetCurrentReport(tReportType::AutoTest); 
        if (oldState != St::AutoRunning) {
            PanTestTree->TreeView.takeTopLevelItem(0);
            PanTestTree->TreeView.insertTopLevelItem(0, Project.GetAutoTestTree());
            Project.ExpandTestTree(Project.GetAutoTestTree(), true); // TODO: expand all auto tree
        }
        break;
    case St::AutoRunning: break;
    case St::TestProc: PanReport->SetCurrentReport(tReportType::TestProc); break;
    case St::Reports: PanReport->SetCurrentReport(tReportType::Reports); break;
    }
    bool isInit = (State == St::Init);
    bool isTestStopped = ((State == St::ManualStopped) || (State == St::AutoStopped));
    bool isTestRunning = ((State == St::ManualRunning) || (State == St::AutoRunning));
    bool isConfig = (State == St::Config);
    bool isTestProc = (State == St::TestProc);
    bool isManual = ((State == St::ManualRunning) || (State == St::ManualStopped));

    PanControl->btnAutoTest->setEnabled(!isInit);
    PanControl->btnManualTest->setEnabled(!isInit);
    PanControl->btnConfig->setEnabled(!isInit);
    PanControl->btnReports->setEnabled(!isInit);
    PanControl->btnTestProc->setEnabled(!isInit);

    PanControl->btnStart->setEnabled(isTestStopped);
    PanControl->btnStop->setEnabled(isTestRunning);
    PanControl->cbOperatorName->setEnabled(!isTestRunning);
    PanControl->cbDutName->setEnabled(isTestProc || isInit);
    PanControl->cbSpecVersion->setEnabled(isTestProc || isInit);
    
    if (Project.TPInfo.TP != nullptr) {
        tPanPetrel* pan = Project.TPInfo.TP->GetPanDutCfg();
        if (pan != nullptr) pan->SetLayout(isConfig ? 1 : 0);

        pan = Project.TPInfo.TP->GetPanDptCfg();
        if (pan != nullptr) pan->SetLayout(isConfig ? 1 : 0);
    }

    if (isTestStopped || isTestRunning) {
        PanTestTree->SetLayout(1);
    } else {
        PanTestTree->SetLayout(0);
        ArrangeDocks();
    }

    if ((oldState == St::ManualRunning) && (State == St::ManualStopped)) { // Stopping manual test
        //Project.InitManualTest();
    }

    if ((oldState == St::ManualStopped) && (State != St::ManualRunning)) { // Switch from manual test tab
        Project.DoneManualTest();
    }

    PanTestDialog->Show(isManual);
    //PanControl->progTestProgress->setEnabled(isConfig);
}

void tPetrelTT::LoadPanelConfig() {
    //Log->AddNormalMessage("Loading parameters...");
    QSettings Settings;
    Settings.beginGroup("SidePanels");
    for (tPanel* pan : SidePanels) {
        qDebug() << pan->GetCaption();
        QStringList panCfg = Settings.value(pan->GetCaption(), ",1").toString().split(',');
        int id = pan->GetId();
        pan->SetLayout(panCfg[1].toInt());
    }
    Settings.endGroup();
}

void tPetrelTT::LoadProjectConfig() {
    Project.GeneralParamsSuperGroup.LoadFromConfig();
    auto par = Project.ParGrpProject->GetParamByStorage(&Project.Cfg.OperatorName);
    QString opName = par->GetCurValueAsQString();

    for (const QString& s : Project.Cfg.OperatorList) {
        PanControl->cbOperatorName->addItem(s);
    }
    par->TrySetCurValueFromQString(opName, tParamSrc::Config, false);
}

void tPetrelTT::SaveConfig() {
    ///    ParamApp->SaveToConfig(); // Paths
    ///    Project.ParamAppVersion->SaveToConfig(); // Write only
    auto cb = PanControl->cbOperatorName;
    auto& ol = Project.Cfg.OperatorList;
    ol.clear();
    //Project.Cfg.OperatorList.append(PanControl->cbOperatorName->currentText());
    int n = cb->count();
    QString s;
    for (int i = 0; i < n; i++) {
        s = cb->itemText(i);
        if (!s.isEmpty())
            ol.append(s);
    }
    s = cb->currentText();
    if (!s.isEmpty() && !ol.contains(s))
        ol.append(s);

    //Project.Cfg.OperatorList.removeDuplicates();
    Project.GeneralParamsSuperGroup.SaveToConfig();
    QSettings Settings;
    // Side panels
    Settings.beginGroup("SidePanels");
    for (tPanel* pan : SidePanels) {
        // Panel Caption, Layout, Dock, 
        auto par = pan->parentWidget();
        QString panCfg = QString("%1,%2").arg(par == DockLeft ? "LeftDock" : "RightDock").arg(pan->GetCurLayout());
        Settings.setValue(pan->GetCaption(), panCfg);
    }
    Settings.endGroup();
};

void tPetrelTT::closeEvent(QCloseEvent* event) {
    SaveConfig();
    QMainWindow::closeEvent(event);
}

void tPetrelTT::ArrangeDocks() {
    //DockLeft->setAutoFillBackground(true);
    //DockCenter->setAutoFillBackground(true);
    //DockRight->setAutoFillBackground(true);

    if (DockLeft == nullptr) return;
    if (DockRight == nullptr) return;
    if (DockCenter == nullptr) return;

    DockLeft->slotScrollV(0); // Why the hell is it needed?
    DockCenter->slotScrollV(0);
    DockRight->slotScrollV(0);

    int borderX = 2;
    int borderY = 2;
    int w = width() - 1 - borderX - borderX;
    int h = height() - 1 - borderY;
    int dockY = DockLeft->GetMarginTop();
    int dockH = h - dockY - DockLeft->GetMarginBottom();
    int marginX = DockLeft->GetMarginRight() / 2;


    // When resize to small, AllPanelsSize is greater than Dock height => shows scrollbar
    DockLeft->SetMaxDockHeight(dockH);
    DockCenter->SetMaxDockHeight(dockH);
    DockRight->SetMaxDockHeight(dockH);

    int dlW = DockLeft->width();
    int dlX = DockLeft->GetMarginLeft();
    DockLeft->move(dlX, dockY);
    PanTestTree->SetHeight(dockH - PanTestTree->pos().y());// -DockLeft->GetMarginBottom());// -PanReport->pos().y());

    int drW = DockRight->width();
    int drX = w - DockRight->width() - DockRight->GetMarginRight();
    DockRight->move(drX, dockY);
    PanLog->SetHeight(dockH - PanLog->pos().y());

    int dcX = dlX + DockLeft->width() + marginX;
    int dcW = drX - dcX - marginX;
    DockCenter->move(dcX, dockY);
    DockCenter->resize(dcW, dockH); // Only W used
    PanReport->SetHeight(dockH - PanReport->pos().y());
}

void tPetrelTT::resizeEvent(QResizeEvent* event) {
    ArrangeDocks();
    event->accept();
}

void tPetrelTT::LoadTestProcedure() {
    CloseTestProcedure();
    // Connect to dll
    SetState(St::Init);
    if (!Project.Cfg.TestSpecsVer.isEmpty())
        Project.CreateTestProcedure();
    if (Project.TPInfo.TP == nullptr) return;
    
//    DockLeft->Remove(PanDutConfig);
    ///PanDutConfig = 
    Project.TPInfo.TP->MakePanDutCfg(DockLeft, ePanDutCfgId);
    ///DockLeft->Add(PanDutConfig);
    DockLeft->Add(Project.TPInfo.TP->GetPanDutCfg());
    //PanDutConfig->SetLayout(0);
    Project.TPInfo.TP->GetPanDutCfg()->SetLayout(0);

//    DockLeft->Remove(PanDptConfig);
    ///PanDptConfig = 
    Project.TPInfo.TP->MakePanDptCfg(DockLeft, ePanDptCfgId);
    DockLeft->Add(Project.TPInfo.TP->GetPanDptCfg());
    Project.TPInfo.TP->GetPanDptCfg()->SetLayout(0);

    if (Project.TPInfo.GetValid()) SetState(St::TestProc);

    connect(Project.TPInfo.TP, &tTestProcedure::sigStartManualTest, this, &tPetrelTT::slotStartManualTest);
    connect(Project.TPInfo.TP, &tTestProcedure::sigShowMessage, this, &tPetrelTT::slotShowMessage);
    connect(Project.TPInfo.TP, &tTestProcedure::sigRequestSn, this, &tPetrelTT::slotRequestSn);
    connect(this, &tPetrelTT::sigMessageResult, Project.TPInfo.TP, &tTestProcedure::slotMessageResult);
}

void tPetrelTT::CloseTestProcedure() {
    if (Project.TPInfo.TP == nullptr) return;
    // Connect to dll
    SetState(St::Init);
    DockLeft->Remove(Project.TPInfo.TP->GetPanDutCfg());
    DockLeft->Remove(Project.TPInfo.TP->GetPanDptCfg());

    disconnect(Project.TPInfo.TP, &tTestProcedure::sigStartManualTest, this, &tPetrelTT::slotStartManualTest);
    disconnect(Project.TPInfo.TP, &tTestProcedure::sigShowMessage, this, &tPetrelTT::slotShowMessage);
    disconnect(this, &tPetrelTT::sigMessageResult, Project.TPInfo.TP, &tTestProcedure::slotMessageResult);

    Project.CloseTestProcedure();
    ///DockLeft->Remove(PanDutConfig);
    ///PanDutConfig = nullptr;
    ///DockLeft->Remove(PanDptConfig);
    ///PanDptConfig = nullptr;
}

void tPetrelTT::slotSpecVerChanged() {
    Project.Cfg.TestSpecsVer = PanControl->GetSpecsVer();
    if (Project.Cfg.TestSpecsVer.isEmpty()) CloseTestProcedure();
    else LoadTestProcedure();
}

void tPetrelTT::InitTestProcedure() {
    Logger.LogSystemMessage("Looking for test procedures...");
    Project.BuildDirNames();
    Project.DiscoverTestProcedures(); // Call from better spot
    QString tmpDutName = Project.Cfg.DutName; // Value from config
    QString tmpSpecVer = Project.Cfg.TestSpecsVer; // Value from config
    
    PanControl->PopulateDutList(Project.DutNameList);
    PanControl->TrySetDutName(tmpDutName, false);
    // if new name != old name, rescan TPs
    if (tmpDutName != Project.Cfg.DutName) {
        Project.Cfg.DutName = tmpDutName;
        Project.BuildDirNames();
        //Project.DiscoverTestProcedures(); // Call from better spot
    }


    Project.DiscoverSpecVersions();
    PanControl->PopulateSpecVerList(Project.SpecVerList);
    Project.Cfg.TestSpecsVer = PanControl->TrySetSpecVer(tmpSpecVer);
    qDebug() << "Cfg.TestSpecsVer" << Project.Cfg.TestSpecsVer;
}

void tPetrelTT::slotDutChanged() {
    Project.Cfg.TestSpecsVer = "";
    PopulateTestSpecVersions();
    LoadTestProcedure();
}

void tPetrelTT::PopulateTestSpecVersions() {
    Project.Cfg.DutName = PanControl->cbDutName->currentText();
    Project.BuildDirNames();
    Project.DiscoverSpecVersions();
    PanControl->PopulateSpecVerList(Project.SpecVerList); // This causes TrySetSpecVer and (if IsLoadTp) slotSelectSpec->LoadTestProcedure();
    Project.Cfg.TestSpecsVer = PanControl->TrySetSpecVer(Project.Cfg.TestSpecsVer);
    qDebug() << "Cfg.TestSpecsVer" << Project.Cfg.TestSpecsVer;
    Project.Cfg.ReportCurrent->Refresh();
}

void tPetrelTT::slotTestGroupChanged(const QString& groupName) {
    tTestDialog* pDialog = nullptr;
    if (State == St::ManualStopped)
        Project.SetCurrentGroupName(groupName);
    QString caption = "Test " + groupName;
    if (Project.TPInfo.TP != nullptr) {
        if (State == St::ManualStopped) {
            pDialog = Project.TPInfo.TP->GetManualDialog(groupName); // Hide previous and Show new
         }
    }
    PanTestDialog->SetTestDialog(pDialog);
    PanTestDialog->SetCaption(caption);
    qDebug() << "Petrel: Selected test" << groupName;
}

void tPetrelTT::slotStartManualTest(const QString& testName) { // From TP
    if (State != St::ManualStopped) return;
    SetState(St::ManualRunning);
    if (!Project.StartManualTest(testName))
        SetState(St::ManualStopped);
}

void tPetrelTT::slotTestFinished(tTestStatus status) {
    switch (State) {
    case St::AutoRunning: 
        if (!Project.TestRunner.GetRunningTest()) SetState(St::AutoStopped);
        break;
    case St::ManualRunning: SetState(St::ManualStopped); break;
    }
}

void tPetrelTT::slotShowMessage(QMessageBox* msgBox) { // From TP
    int result = msgBox->exec();
    emit sigMessageResult(result);
}

void tPetrelTT::slotRequestSn(QString sn) { // From TP
    int result = 0;
    if (sn.isEmpty()) {
        //int result = msgBox->exec();
        tSerialNumberDialog snDlg;
        result = snDlg.GetSerialNumber(this, sn);
    }
    Project.SetSerialNumber(sn);
    emit sigMessageResult(result); // In case setting SN is a test
}

void tPetrelTT::slotStartTest() { // Start button pressed
    switch (State) {
    case St::AutoStopped:
        SetState(St::AutoRunning);
        Project.StartAutoTests();
        break;
    case St::ManualStopped: // Run default test for the current group
        SetState(St::ManualRunning);
        Project.StartManualTest(Project.GetCurrentGroupName()); // TODO: get the group name from test tree
        break;
    default: qDebug() << "Should never hit slotStartTest()::default";
    }
}

#pragma once

#include <QMainWindow>

class QTreeWidget;
class QTreeWidgetItem;
class QPlainTextEdit;
class IrrlichtViewport;

class MainWindow final : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    void createSceneDock();
    void createInspectorDock();
    void createOutputDock();
    void createMenus();
    void updateInspector(QTreeWidgetItem* item);

    IrrlichtViewport* viewport_ = nullptr;
    QTreeWidget* sceneTree_ = nullptr;
    QTreeWidgetItem* cubeItem_ = nullptr;
    QPlainTextEdit* inspector_ = nullptr;
    QPlainTextEdit* output_ = nullptr;
};

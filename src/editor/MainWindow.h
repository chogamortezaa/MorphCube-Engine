#pragma once

#include <QMainWindow>

class QTreeWidget;
class QTreeWidgetItem;
class QDockWidget;
class QPlainTextEdit;
class D3D11Viewport;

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

    D3D11Viewport* viewport_ = nullptr;
    QTreeWidget* sceneTree_ = nullptr;
    QPlainTextEdit* inspector_ = nullptr;
    QPlainTextEdit* output_ = nullptr;
};

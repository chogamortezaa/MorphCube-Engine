#pragma once

#include <QMainWindow>
#include "scene/SceneDocument.h"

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
    void rebuildSceneTree();
    void updateInspector(QTreeWidgetItem* item);
    void saveScene();
    void openScene();

    MorphCube::SceneDocument scene_;
    QString currentScenePath_;
    IrrlichtViewport* viewport_ = nullptr;
    QTreeWidget* sceneTree_ = nullptr;
    QTreeWidgetItem* cubeItem_ = nullptr;
    QPlainTextEdit* inspector_ = nullptr;
    QPlainTextEdit* output_ = nullptr;
};

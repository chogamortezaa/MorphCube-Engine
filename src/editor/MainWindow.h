#pragma once

#include <QMainWindow>
#include "scene/SceneDocument.h"

class QTreeWidget;
class QTreeWidgetItem;
class QPlainTextEdit;
class QWidget;
class QLabel;
class QDoubleSpinBox;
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
    void applyInspectorTransform();
    void saveScene();
    void openScene();
    void inspectGltfModel();

    MorphCube::SceneDocument scene_;
    QString currentScenePath_;
    IrrlichtViewport* viewport_ = nullptr;
    QTreeWidget* sceneTree_ = nullptr;
    QTreeWidgetItem* cubeItem_ = nullptr;
    QWidget* inspectorPanel_ = nullptr;
    QLabel* inspectorInfo_ = nullptr;
    QDoubleSpinBox* positionEditors_[3] = {nullptr, nullptr, nullptr};
    QDoubleSpinBox* rotationEditors_[3] = {nullptr, nullptr, nullptr};
    QDoubleSpinBox* scaleEditors_[3] = {nullptr, nullptr, nullptr};
    QString selectedNodeId_;
    bool updatingInspector_ = false;
    QPlainTextEdit* output_ = nullptr;
};

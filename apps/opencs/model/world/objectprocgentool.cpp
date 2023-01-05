#include "objectprocgentool.hpp"

#include <cmath>
#include <fstream>
#include <random>

#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QUndoStack>
#include <QVBoxLayout>
#include <QWidget>

#include <boost/algorithm/string.hpp>
#include <boost/lexical_cast.hpp>

#include <components/debug/debuglog.hpp>

#include "../doc/document.hpp"
#include "../world/idtable.hpp"
#include "cellcoordinates.hpp"
#include "columnbase.hpp"
#include "commandmacro.hpp"
#include "commands.hpp"

CSMWorld::ProceduralGenerationObject::ProceduralGenerationObject(CSMDoc::Document& document, QWidget* parent)
    : QGroupBox(parent)
{

    mGeneratedObjectGroupBoxLayout = new QHBoxLayout;

    setObjectName("generatedObjectGroupBox");
    setStyleSheet("QGroupBox {padding: 1px; margin: 1px; border: 1px; text-align: left;}");
    setStyleSheet("QLabel {padding: 1px; margin: 1px; border: 1px; text-align: left;}");
    setStyleSheet("QPushButton {padding: 3px; margin: 3px; border: 1px solid black; text-align: left;}");

    mLevelLabel = new QLabel();
    QPushButton* removeLevel = new QPushButton("<", this);
    QPushButton* addLevel = new QPushButton(">", this);

    updateLevel();

    connect(removeLevel, &QAbstractButton::clicked, this, &ProceduralGenerationObject::removeLevel);
    connect(addLevel, &QAbstractButton::clicked, this, &ProceduralGenerationObject::addLevel);

    mObjectNameList = new QComboBox(this);
    CSMWorld::IdTable& referenceablesTable = dynamic_cast<CSMWorld::IdTable&>(
        *document.getData().getTableModel(CSMWorld::UniversalId::Type_Referenceables));
    for (int j = 0; j < referenceablesTable.rowCount(); ++j)
    {
        mObjectNameList->addItem(QString::fromStdString(referenceablesTable.getId(j)));
    }

    QLabel* chanceLabel;
    chanceLabel = new QLabel(tr("%"));
    mProbability = new QDoubleSpinBox;
    mProbability->setRange(0.f, 1.f);
    mProbability->setSingleStep(0.1f);
    mProbability->setValue(0.7f);
    mProbability->setDecimals(5);

    QLabel* ltexLabel;
    ltexLabel = new QLabel(tr("Tex:"));
    mTextureList = new QComboBox;
    CSMWorld::IdTable& ltexTable
        = dynamic_cast<CSMWorld::IdTable&>(*document.getData().getTableModel(CSMWorld::UniversalId::Type_LandTextures));
    for (int j = 0; j < ltexTable.rowCount(); ++j)
    {
        std::string terrainId = ltexTable.getId(j);
        std::size_t hashlocation = terrainId.find("#");
        int terrainNum = stoi(terrainId.substr(hashlocation + 1)) + 1;
        QAbstractItemModel* model = mTextureList->model();
        if (terrainTextureIsAlreadyInList(model, terrainNum))
            continue;

        mTextureList->addItem(QString::fromStdString(ltexTable.getId(j).substr(hashlocation)));
    }

    QLabel* followLandShapeLabel;
    followLandShapeLabel = new QLabel(tr("Rotate to land shape factor:"));
    mFollowLandShapeFactor = new QDoubleSpinBox;
    mFollowLandShapeFactor->setDecimals(2);
    mFollowLandShapeFactor->setRange(-3.00f, 3.00f); // 1.0f makes object point to normal direction
    mFollowLandShapeFactor->setValue(0.25f);

    mRandomZRotation = new QCheckBox("Random z-rotation", this);
    mRandomZRotation->setChecked(true);

    QLabel* randomRotationLabel;
    randomRotationLabel = new QLabel(tr("Random xy-rotation"));
    mRandomXYRotation = new QDoubleSpinBox;
    mRandomXYRotation->setDecimals(2);
    mRandomXYRotation->setRange(0.00f, 3.12f); // radians
    mRandomXYRotation->setValue(0.08f);

    QLabel* randomDisplacementLabel;
    randomDisplacementLabel = new QLabel(tr("Random displacement:"));
    mRandomXYDisplacement = new QSpinBox;
    mRandomXYDisplacement->setRange(0, 99999999); // in worldspace units
    mRandomXYDisplacement->setValue(500);

    QLabel* zDisplacementLabel;
    zDisplacementLabel = new QLabel(tr("Z displacement:"));
    mZDisplacement = new QSpinBox;
    mZDisplacement->setRange(-99999999, 99999999); // in worldspace units
    mZDisplacement->setValue(0);

    QLabel* minZHeightLabel;
    minZHeightLabel = new QLabel(tr("Min Z:"));
    mMinimumZHeight = new QSpinBox;
    mMinimumZHeight->setRange(-99999999, 99999999);
    mMinimumZHeight->setValue(-100000);

    QLabel* maxZHeightLabel;
    maxZHeightLabel = new QLabel(tr("Max Z:"));
    mMaximumZHeight = new QSpinBox;
    mMaximumZHeight->setRange(-99999999, 99999999);
    mMaximumZHeight->setValue(100000);

    QLabel* minimumSlopeLabel;
    minimumSlopeLabel = new QLabel(tr("Minimum slope:"));
    mMinimumSlope = new QSpinBox;
    mMinimumSlope->setRange(0, 360);
    mMinimumSlope->setValue(0);

    QLabel* maximumSlopeLabel;
    maximumSlopeLabel = new QLabel(tr("Maximum slope:"));
    mMaximumSlope = new QSpinBox;
    mMaximumSlope->setRange(0, 360);
    mMaximumSlope->setValue(360);

    QLabel* minScaleLabel;
    minScaleLabel = new QLabel(tr("Min scale:"));
    mMinimumScale = new QDoubleSpinBox;
    mMinimumScale->setDecimals(2);
    mMinimumScale->setRange(0.00f, 2.00f);
    mMinimumScale->setValue(1.00f);

    QLabel* maxScaleLabel;
    maxScaleLabel = new QLabel(tr("Max scale:"));
    mMaximumScale = new QDoubleSpinBox;
    mMaximumScale->setDecimals(2);
    mMaximumScale->setRange(0.00f, 2.00f);
    mMaximumScale->setValue(1.00f);

    QLabel* patchSizeMinLabel;
    patchSizeMinLabel = new QLabel(tr("Patch size min:"));
    mMinimumPatchSize = new QSpinBox;
    mMinimumPatchSize->setRange(0, 99999999);
    mMinimumPatchSize->setValue(1);

    QLabel* patchSizeMaxLabel;
    patchSizeMaxLabel = new QLabel(tr("Patch size max:"));
    mMaximumPatchSize = new QSpinBox;
    mMaximumPatchSize->setRange(0, 99999999);
    mMaximumPatchSize->setValue(1);

    mInheritLocation = new QCheckBox("Inherit parent location", this);
    mInheritLocation->setChecked(false);

    mGeneratedObjectGroupBoxLayout->addWidget(mObjectNameList);
    mGeneratedObjectGroupBoxLayout->addWidget(chanceLabel);
    mGeneratedObjectGroupBoxLayout->addWidget(mProbability);
    mGeneratedObjectGroupBoxLayout->addWidget(ltexLabel);
    mGeneratedObjectGroupBoxLayout->addWidget(mTextureList);
    mGeneratedObjectGroupBoxLayout->addWidget(mRandomZRotation);
    mGeneratedObjectGroupBoxLayout->addWidget(randomRotationLabel);
    mGeneratedObjectGroupBoxLayout->addWidget(mRandomXYRotation);
    mGeneratedObjectGroupBoxLayout->addWidget(randomDisplacementLabel);
    mGeneratedObjectGroupBoxLayout->addWidget(mRandomXYDisplacement);
    mGeneratedObjectGroupBoxLayout->addWidget(zDisplacementLabel);
    mGeneratedObjectGroupBoxLayout->addWidget(mZDisplacement);
    mGeneratedObjectGroupBoxLayout->addWidget(minZHeightLabel);
    mGeneratedObjectGroupBoxLayout->addWidget(mMinimumZHeight);
    mGeneratedObjectGroupBoxLayout->addWidget(maxZHeightLabel);
    mGeneratedObjectGroupBoxLayout->addWidget(mMaximumZHeight);
    mGeneratedObjectGroupBoxLayout->addWidget(followLandShapeLabel);
    mGeneratedObjectGroupBoxLayout->addWidget(mFollowLandShapeFactor);
    mGeneratedObjectGroupBoxLayout->addWidget(minimumSlopeLabel);
    mGeneratedObjectGroupBoxLayout->addWidget(mMinimumSlope);
    mGeneratedObjectGroupBoxLayout->addWidget(maximumSlopeLabel);
    mGeneratedObjectGroupBoxLayout->addWidget(mMaximumSlope);
    mGeneratedObjectGroupBoxLayout->addWidget(minScaleLabel);
    mGeneratedObjectGroupBoxLayout->addWidget(mMinimumScale);
    mGeneratedObjectGroupBoxLayout->addWidget(maxScaleLabel);
    mGeneratedObjectGroupBoxLayout->addWidget(mMaximumScale);
    mGeneratedObjectGroupBoxLayout->addWidget(patchSizeMinLabel);
    mGeneratedObjectGroupBoxLayout->addWidget(mMinimumPatchSize);
    mGeneratedObjectGroupBoxLayout->addWidget(patchSizeMaxLabel);
    mGeneratedObjectGroupBoxLayout->addWidget(mMaximumPatchSize);
    mGeneratedObjectGroupBoxLayout->addWidget(removeLevel);
    mGeneratedObjectGroupBoxLayout->addWidget(mLevelLabel);
    mGeneratedObjectGroupBoxLayout->addWidget(addLevel);
    mGeneratedObjectGroupBoxLayout->addWidget(mInheritLocation);

    setLayout(mGeneratedObjectGroupBoxLayout);
}

CSMWorld::ProceduralGenerationObject::~ProceduralGenerationObject() {}

void CSMWorld::ProceduralGenerationObject::setLevel(int level)
{
    mLevel = level;
    updateLevel();
}

void CSMWorld::ProceduralGenerationObject::addLevel()
{
    ++mLevel;
    updateLevel();
}

void CSMWorld::ProceduralGenerationObject::removeLevel()
{
    if (mLevel > 0)
        --mLevel;
    updateLevel();
}

bool CSMWorld::ProceduralGenerationObject::terrainTextureIsAlreadyInList(QAbstractItemModel* model, int terrainNum)
{
    for (int row = 0; row < model->rowCount(); ++row)
    {
        QModelIndex index = model->index(row, 0);
        std::string storedTerrainId = model->data(index).toString().toStdString();
        std::size_t hashlocation = storedTerrainId.find("#");
        int storedTerrainNum = stoi(storedTerrainId.substr(hashlocation + 1)) + 1;
        if (terrainNum == storedTerrainNum)
            return true;
    }
    return false;
}

void CSMWorld::ProceduralGenerationObject::updateLevel()
{
    QString levelLabel = "";
    levelLabel.append(QString::number(mLevel));
    if (mLevel > 0)
        levelLabel.append(" (child)");
    else
        levelLabel.append(" (parent)");
    mLevelLabel->setText(levelLabel);
}

CSMWorld::ObjectProcGenTool::ObjectProcGenTool(CSMDoc::Document& document, QWidget* parent)
    : QWidget(parent, Qt::Window)
    , mDocument(document)
    , mRefNum(0)
{
    createInterface();

    QHBoxLayout* layout = new QHBoxLayout;
    layout->addWidget(mSpinBoxGroup);
    setLayout(layout);
    adjustSize();

    connect(mActionButton, SIGNAL(clicked()), this, SLOT(placeObjectsNow()));
    connect(mNewGenerationObjectButton, SIGNAL(clicked()), this, SLOT(createNewGenerationObject()));
    connect(mDeleteGenerationObjectButton, SIGNAL(clicked()), this, SLOT(deleteGenerationObject()));
    connect(mLoadGenerationSettingsButton, SIGNAL(clicked()), this, SLOT(loadGenerationSettings()));
    connect(mSaveGenerationSettingsButton, SIGNAL(clicked()), this, SLOT(saveGenerationSettings()));
}

CSMWorld::ObjectProcGenTool::~ObjectProcGenTool() {}

void CSMWorld::ObjectProcGenTool::createInterface()
{
    mSpinBoxGroup = new QGroupBox(tr("Procedural generation (objects)"));

    mCornerALabel = new QLabel(tr("Cell corner A:"));

    mCellXSpinBoxCornerA = new QSpinBox;
    mCellXSpinBoxCornerA->setRange(-99999999, 99999999);
    mCellXSpinBoxCornerA->setValue(0);

    mCellYSpinBoxCornerA = new QSpinBox;
    mCellYSpinBoxCornerA->setRange(-99999999, 99999999);
    mCellYSpinBoxCornerA->setValue(0);

    mCornerBLabel = new QLabel(tr("Cell corner B:"));

    mCellXSpinBoxCornerB = new QSpinBox;
    mCellXSpinBoxCornerB->setRange(-99999999, 99999999);
    mCellXSpinBoxCornerB->setValue(0);

    mCellYSpinBoxCornerB = new QSpinBox;
    mCellYSpinBoxCornerB->setRange(-99999999, 99999999);
    mCellYSpinBoxCornerB->setValue(0);

    mDeleteGenerationObjectButton = new QPushButton("-", this);
    mNewGenerationObjectButton = new QPushButton("+", this);
    mDeleteGenerationObjectButton->setStyleSheet("border: 1px solid #000000; border-radius:8px;");
    mNewGenerationObjectButton->setStyleSheet("border: 1px solid #000000; border-radius:8px;");
    QHBoxLayout* deleteNewButtonsLayout = new QHBoxLayout;
    deleteNewButtonsLayout->addWidget(mDeleteGenerationObjectButton);
    deleteNewButtonsLayout->addWidget(mNewGenerationObjectButton);

    mLoadGenerationSettingsButton = new QPushButton("Load...", this);
    mSaveGenerationSettingsButton = new QPushButton("Save...", this);

    mActionButton = new QPushButton("Generate!", this);

    mMainLayout = new QVBoxLayout;
    mCellCoordinatesQHBoxLayout = new QHBoxLayout;
    mCellCoordinatesQVBoxLayoutA = new QVBoxLayout;
    mCellCoordinatesQVBoxLayoutB = new QVBoxLayout;

    mGeneratedObjectsLayout = new QVBoxLayout;
    mGeneratedObjectsLayout->setSizeConstraint(QLayout::SetFixedSize);
    mGeneratedObjectsLayout->setSpacing(0);
    mGeneratedObjectsLayout->setContentsMargins(0, 0, 0, 0);

    mCellCoordinatesQVBoxLayoutA->addWidget(mCornerALabel);
    mCellCoordinatesQVBoxLayoutA->addWidget(mCellXSpinBoxCornerA);
    mCellCoordinatesQVBoxLayoutA->addWidget(mCellYSpinBoxCornerA);
    mCellCoordinatesQVBoxLayoutB->addWidget(mCornerBLabel);
    mCellCoordinatesQVBoxLayoutB->addWidget(mCellXSpinBoxCornerB);
    mCellCoordinatesQVBoxLayoutB->addWidget(mCellYSpinBoxCornerB);
    mCellCoordinatesQHBoxLayout->addLayout(mCellCoordinatesQVBoxLayoutA);
    mCellCoordinatesQHBoxLayout->addLayout(mCellCoordinatesQVBoxLayoutB);
    mCellXSpinBoxCornerA->setStyleSheet("QSpinBox {padding: 1px; margin: 1px; border: 1px; text-align: left;}");
    mCellYSpinBoxCornerA->setStyleSheet("QSpinBox {padding: 1px; margin: 1px; border: 1px; text-align: left;}");
    mCellXSpinBoxCornerB->setStyleSheet("QSpinBox {padding: 1px; margin: 1px; border: 1px; text-align: left;}");
    mCellYSpinBoxCornerB->setStyleSheet("QSpinBox {padding: 1px; margin: 1px; border: 1px; text-align: left;}");
    mCellXSpinBoxCornerA->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Maximum);
    mCellYSpinBoxCornerA->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Maximum);
    mCellXSpinBoxCornerB->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Maximum);
    mCellYSpinBoxCornerB->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Maximum);

    QGroupBox* generatedObjectsGroupBox; // layout holding all generation objects
    generatedObjectsGroupBox = new QGroupBox;
    generatedObjectsGroupBox->setObjectName("generatedObjectsGroupBox");
    generatedObjectsGroupBox->setStyleSheet(
        "QGroupBox#generatedObjectsGroupBox {margin: 0px;padding: 0px; border: 0px;}");
    generatedObjectsGroupBox->setContentsMargins(0, 0, 0, 0);
    generatedObjectsGroupBox->setLayout(mGeneratedObjectsLayout);

    QScrollArea* scrollArea;
    scrollArea = new QScrollArea;
    scrollArea->setWidget(generatedObjectsGroupBox);

    createNewGenerationObject();

    mMainLayout->addLayout(mCellCoordinatesQHBoxLayout);
    mMainLayout->addWidget(scrollArea);
    mMainLayout->addLayout(deleteNewButtonsLayout);
    mMainLayout->addWidget(mLoadGenerationSettingsButton);
    mMainLayout->addWidget(mSaveGenerationSettingsButton);
    mMainLayout->addWidget(mActionButton);
    mSpinBoxGroup->setLayout(mMainLayout);
}

void CSMWorld::ObjectProcGenTool::createNewGenerationObject()
{
    ProceduralGenerationObject* generationObject = new CSMWorld::ProceduralGenerationObject(mDocument, this);
    mGenerationObjects.emplace_back(generationObject);
    mGeneratedObjectsLayout->addWidget(generationObject);
}

void CSMWorld::ObjectProcGenTool::deleteGenerationObject()
{
    if (mGenerationObjects.size() > 1)
    {
        QWidget* toBeDeleted;
        if ((toBeDeleted = mGeneratedObjectsLayout->takeAt(mGeneratedObjectsLayout->count() - 1)->widget()) != 0)
            delete toBeDeleted;

        mGenerationObjects.pop_back();
    }
}

void CSMWorld::ObjectProcGenTool::loadGenerationSettings()
{
    QString fileName
        = QFileDialog::getOpenFileName(this, tr("Open Procedural Generation Data"), "", tr("Data files (*.*)"));
    std::ifstream settingsFile(fileName.toUtf8().constData());
    std::string line;
    long unsigned int objectCount = 0;

    if (settingsFile.is_open())
    {
        while (!settingsFile.eof() && !settingsFile.fail())
        {
            getline(settingsFile, line);

            size_t i = 0;

            while (i < line.size() && std::isspace(line[i], std::locale::classic())) // skip whitespaces
            {
                ++i;
            }
            if (i >= line.size())
                continue;

            if (line[i] == '#') // skip comment
                continue;

            if (line.find("endRecord") != std::string::npos)
            {
                ++objectCount;
                continue;
            }

            size_t settingEnd = line.find('=', i);
            if (settingEnd == std::string::npos)
            {
                std::stringstream error;
                error << "can't read procedural generation setting file";
                throw std::runtime_error(error.str());
            }

            std::string setting = line.substr(i, (settingEnd - i));
            boost::algorithm::trim(setting);

            size_t valueBegin = settingEnd + 1;
            std::string value = line.substr(valueBegin);
            boost::algorithm::trim(value);

            if (mGenerationObjects.size() <= objectCount)
                createNewGenerationObject();
            ProceduralGenerationObject* generationObject = mGenerationObjects[objectCount];

            if (setting == "objectName")
            {
                int index = generationObject->mObjectNameList->findText(QString::fromStdString(value));
                generationObject->mObjectNameList->setCurrentIndex(index);
            }

            if (setting == "objectSpawnChance")
            {
                generationObject->mProbability->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "terrainTextureId")
            {
                int index = generationObject->mTextureList->findText(QString::fromStdString(value));
                generationObject->mTextureList->setCurrentIndex(index);
            }

            if (setting == "randomZRotation")
            {
                generationObject->mRandomZRotation->setChecked(boost::lexical_cast<bool>(value));
            }

            if (setting == "randomXYRotation")
            {
                generationObject->mRandomXYRotation->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "randomDisplacement")
            {
                generationObject->mRandomXYDisplacement->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "zDisplacement")
            {
                generationObject->mZDisplacement->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "minZHeight")
            {
                generationObject->mMinimumZHeight->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "maxZHeight")
            {
                generationObject->mMaximumZHeight->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "followLandShapeFactor")
            {
                generationObject->mFollowLandShapeFactor->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "minimumSlope")
            {
                generationObject->mMinimumSlope->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "maximumSlope")
            {
                generationObject->mMaximumSlope->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "minScale")
            {
                generationObject->mMinimumScale->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "maxScale")
            {
                generationObject->mMaximumScale->setValue(boost::lexical_cast<double>(value));
            }
            if (setting == "patchSizeMin")
            {
                generationObject->mMinimumPatchSize->setValue(boost::lexical_cast<double>(value));
            }
            if (setting == "patchSizeMax")
            {
                generationObject->mMaximumPatchSize->setValue(boost::lexical_cast<double>(value));
            }
            if (setting == "level")
            {
                generationObject->setLevel(static_cast<int>(boost::lexical_cast<double>(value)));
            }
            if (setting == "inheritLocation")
            {
                generationObject->mInheritLocation->setChecked(boost::lexical_cast<bool>(value));
            }
        }
    }
    settingsFile.close();
}

void CSMWorld::ObjectProcGenTool::saveGenerationSettings()
{
    std::ofstream settingsFile;
    settingsFile.open("procgendata.txt");
    settingsFile << "# This file was saved in OpenCS, and holds settings for procedurally generated objects. \n";
    for (auto const& generationObject : mGenerationObjects)
    {
        settingsFile << "# Id of object \n";
        settingsFile << "objectName = " << generationObject->mObjectNameList->currentText().toUtf8().constData()
                     << "\n";
        settingsFile << "# Spawn chance of object, float, min 0.0, max 1.0 \n";
        settingsFile << "objectSpawnChance = " << generationObject->mProbability->value() << "\n";
        settingsFile << "# Id of the suitable terrain texture \n";
        settingsFile << "terrainTextureId = " << generationObject->mTextureList->currentText().toUtf8().constData()
                     << "\n";
        settingsFile << "# Random Z rotation (bool). \n";
        settingsFile << "randomZRotation = " << generationObject->mRandomZRotation->isChecked() << "\n";
        settingsFile << "# Random X and Y rotation (in radians). Randomized for + and -, therefore the value here "
                        "should be halved. \n";
        settingsFile << "randomXYRotation = " << generationObject->mRandomXYRotation->value() << "\n";
        settingsFile << "# Random displacement. Randomized for + and -, therefore the value here should be halved. \n";
        settingsFile << "randomDisplacement = " << generationObject->mRandomXYDisplacement->value() << "\n";
        settingsFile << "# Fixed Z displacement, used to push object into ground or vice versa. \n";
        settingsFile << "zDisplacement = " << generationObject->mZDisplacement->value() << "\n";
        settingsFile << "# Minimum Z-level that is allowed for generation, e.g. waterlevel (z = 0.0). \n";
        settingsFile << "minZHeight = " << generationObject->mMinimumZHeight->value() << "\n";
        settingsFile << "# Maximum Z-level that is allowed for generation, e.g. waterlevel (z = 0.0). \n";
        settingsFile << "maxZHeight = " << generationObject->mMaximumZHeight->value() << "\n";
        settingsFile << "# Used to control object leaning towards downhill. Value 0.0 is vertical, value of 1.0 is "
                        "normal to ground. \n";
        settingsFile << "# Values above 1.0 are leaning more towards horizontal. \n";
        settingsFile << "followLandShapeFactor = " << generationObject->mFollowLandShapeFactor->value() << "\n";
        settingsFile << "# Minimum terrain slope (in degrees). \n";
        settingsFile << "minimumSlope = " << generationObject->mMinimumSlope->value() << "\n";
        settingsFile << "# Maximum terrain slope (in degrees). \n";
        settingsFile << "maximumSlope = " << generationObject->mMaximumSlope->value() << "\n";
        settingsFile << "# Minimum scale of object. \n";
        settingsFile << "minScale = " << generationObject->mMinimumScale->value() << "\n";
        settingsFile << "# Maximum scale of object. \n";
        settingsFile << "maxScale = " << generationObject->mMaximumScale->value() << "\n";
        settingsFile << "# Patch size min (instances per spawn group). \n";
        settingsFile << "patchSizeMin = " << generationObject->mMinimumPatchSize->value() << "\n";
        settingsFile << "# Patch size max (instances per spawn group). \n";
        settingsFile << "patchSizeMax = " << generationObject->mMaximumPatchSize->value() << "\n";
        settingsFile << "# Level in hierarchy (integer). \n";
        settingsFile << "level = " << generationObject->mLevel << "\n";
        settingsFile << "# Inherit parent location \n";
        settingsFile << "inheritLocation = " << generationObject->mInheritLocation->isChecked() << "\n";
        settingsFile << "# END OF THE RECORD \n";
        settingsFile << "endRecord"
                     << "\n";
        settingsFile << "\n";
    }
    settingsFile.close();
}

void CSMWorld::ObjectProcGenTool::generateChildObject(int objectCount, float xWorldPos, float yWorldPos, int cellX,
    int cellY, QVariant landPointer, int landshapeColumn, GenerationData* parentData)
{
    ProceduralGenerationObject* generationObject = mGenerationObjects[objectCount];

    std::random_device rd;
    std::mt19937 mt(rd());

    std::uniform_real_distribution<double> distZeroToOne(0.0, 1.0);
    std::uniform_real_distribution<double> distZRotation(-3.12 * generationObject->mRandomZRotation->isChecked(),
        3.12 * generationObject->mRandomZRotation->isChecked());
    std::uniform_real_distribution<double> distXAndYRotation(
        -generationObject->mRandomXYRotation->value(), generationObject->mRandomXYRotation->value());
    std::uniform_real_distribution<double> distScales(
        generationObject->mMinimumScale->value(), generationObject->mMaximumScale->value());
    std::uniform_int_distribution<int> distDisplacement(
        -generationObject->mRandomXYDisplacement->value(), generationObject->mRandomXYDisplacement->value());

    if (distZeroToOne(mt) < generationObject->mProbability->value())
    {
        int patchSize = generationObject->mMinimumPatchSize->value()
            + distZeroToOne(mt) * generationObject->mMaximumPatchSize->value();
        for (int patchCounter = 0; patchCounter < patchSize; ++patchCounter)
        {
            double angleOfDisplacement = distZeroToOne(mt) * osg::PI * 2;
            double displacement = distDisplacement(mt);
            double xDisplacement = sin(angleOfDisplacement) * displacement;
            double yDisplacement = cos(angleOfDisplacement) * displacement;

            float scale = 1.0f;
            if (generationObject->mMaximumScale->value() - generationObject->mMinimumScale->value() >= 0.01f)
                scale = distScales(mt);

            GenerationData generationData;

            generationData.mObjectId = generationObject->mObjectNameList->currentText();
            if (generationObject->mInheritLocation->isChecked())
            {
                generationData.mXWorldPos = parentData->mXWorldPos;
                generationData.mYWorldPos = parentData->mYWorldPos;
                generationData.mXRotation = parentData->mXRotation;
                generationData.mYRotation = parentData->mYRotation;
                generationData.mZRotation = parentData->mZRotation;
                generationData.mFollowLandShapeFactor = parentData->mFollowLandShapeFactor;
                generationData.mZDisplacement = parentData->mZDisplacement;
            }
            else
            {
                generationData.mXWorldPos = xWorldPos + xDisplacement;
                generationData.mYWorldPos = yWorldPos + yDisplacement;
                generationData.mXRotation = distXAndYRotation(mt);
                generationData.mYRotation = distXAndYRotation(mt);
                generationData.mZRotation = distZRotation(mt);
                generationData.mFollowLandShapeFactor = generationObject->mFollowLandShapeFactor->value();
                generationData.mZDisplacement = generationObject->mZDisplacement->value();
            }
            generationData.mMinZHeight = generationObject->mMinimumZHeight->value();
            generationData.mMaxZHeight = generationObject->mMaximumZHeight->value();
            generationData.mMinimumSlope = generationObject->mMinimumSlope->value();
            generationData.mMaximumSlope = generationObject->mMaximumSlope->value();
            generationData.mScale = scale;

            placeObject(landPointer, landshapeColumn, cellX, cellY, generationData);

            long unsigned int childCount = objectCount;
            while (childCount < mGenerationObjects.size() - 1
                && mGenerationObjects[childCount + 1]->mLevel >= generationObject->mLevel + 1)
            {
                if (mGenerationObjects[childCount + 1]->mLevel > generationObject->mLevel + 1)
                {
                    ++childCount;
                    continue;
                }
                childCount++;
                generateChildObject(childCount, generationData.mXWorldPos, generationData.mYWorldPos, cellX, cellY,
                    landPointer, landshapeColumn, &generationData);
            }
        }
    }
}

void CSMWorld::ObjectProcGenTool::generateObjectsForCell(int objectCount, int cellX, int cellY)
{
    const float cellSizeToLandtextureSize = ESM::Land::REAL_SIZE / ESM::Land::LAND_TEXTURE_SIZE;
    const float landTextureSize = 16.0f;

    std::random_device rd;
    std::mt19937 mt(rd());

    const float textureXOffset = 0.75f; //+0.25f textureOffset + 0.5f spawn middle of texture
    const float textureYOffset = 0.25f; //-0.25f textureOffset + 0.5f spawn middle of texture

    CSMWorld::IdTable& landTable
        = dynamic_cast<CSMWorld::IdTable&>(*mDocument.getData().getTableModel(CSMWorld::UniversalId::Type_Land));
    int textureColumn = landTable.findColumnIndex(CSMWorld::Columns::ColumnId_LandTexturesIndex);
    int landshapeColumn = landTable.findColumnIndex(CSMWorld::Columns::ColumnId_LandHeightsIndex);
    std::string cellId(CSMWorld::CellCoordinates::generateId(cellX, cellY));
    CSMWorld::LandTexturesColumn::DataType landTexPointer
        = landTable.data(landTable.getModelIndex(cellId, textureColumn))
              .value<CSMWorld::LandTexturesColumn::DataType>();
    QVariant landPointer = landTable.data(landTable.getModelIndex(cellId, landshapeColumn));

    ProceduralGenerationObject* generationObject = mGenerationObjects[objectCount];

    std::uniform_real_distribution<double> distZeroToOne(0.0, 1.0);
    std::uniform_real_distribution<double> distZRotation(-3.12 * generationObject->mRandomZRotation->isChecked(),
        3.12 * generationObject->mRandomZRotation->isChecked());
    std::uniform_real_distribution<double> distXAndYRotation(
        -generationObject->mRandomXYRotation->value(), generationObject->mRandomXYRotation->value());
    std::uniform_real_distribution<double> distScales(
        generationObject->mMinimumScale->value(), generationObject->mMaximumScale->value());
    std::uniform_int_distribution<int> distDisplacement(
        -generationObject->mRandomXYDisplacement->value(), generationObject->mRandomXYDisplacement->value());
    std::size_t hashlocation = generationObject->mTextureList->currentText().toStdString().find("#");

    for (int xInCell = 0; xInCell < landTextureSize; ++xInCell)
    {
        for (int yInCell = 0; yInCell < landTextureSize; ++yInCell)
        {
            if (landTexPointer[yInCell * landTextureSize + xInCell]
                != stoi(generationObject->mTextureList->currentText().toStdString().substr(hashlocation + 1)) + 1)
                continue;

            if (distZeroToOne(mt) < generationObject->mProbability->value())
            {
                int patchSize = generationObject->mMinimumPatchSize->value()
                    + distZeroToOne(mt) * generationObject->mMaximumPatchSize->value();
                for (int patchCounter = 0; patchCounter < patchSize; ++patchCounter)
                {
                    double angleOfDisplacement = distZeroToOne(mt) * osg::PI * 2;
                    double displacement = distDisplacement(mt);
                    double xDisplacement = sin(angleOfDisplacement) * displacement;
                    double yDisplacement = cos(angleOfDisplacement) * displacement;

                    float scale = 1.0f;
                    if (generationObject->mMaximumScale->value() - generationObject->mMinimumScale->value() >= 0.01f)
                        scale = distScales(mt);

                    GenerationData generationData;

                    generationData.mObjectId = generationObject->mObjectNameList->currentText();
                    generationData.mXWorldPos
                        = cellSizeToLandtextureSize * (cellX * landTextureSize + xInCell + textureXOffset)
                        + xDisplacement;
                    generationData.mYWorldPos
                        = cellSizeToLandtextureSize * (cellY * landTextureSize + yInCell + textureYOffset)
                        + yDisplacement;
                    generationData.mXRotation = distXAndYRotation(mt);
                    generationData.mYRotation = distXAndYRotation(mt);
                    generationData.mZRotation = distZRotation(mt);
                    generationData.mFollowLandShapeFactor = generationObject->mFollowLandShapeFactor->value();
                    generationData.mZDisplacement = generationObject->mZDisplacement->value();
                    generationData.mMinZHeight = generationObject->mMinimumZHeight->value();
                    generationData.mMaxZHeight = generationObject->mMaximumZHeight->value();
                    generationData.mMinimumSlope = generationObject->mMinimumSlope->value();
                    generationData.mMaximumSlope = generationObject->mMaximumSlope->value();
                    generationData.mScale = scale;

                    placeObject(landPointer, landshapeColumn, cellX, cellY, generationData);
                    long unsigned int childCount = objectCount;
                    while (childCount < mGenerationObjects.size() - 1
                        && mGenerationObjects[childCount + 1]->mLevel >= generationObject->mLevel + 1)
                    {
                        if (mGenerationObjects[childCount + 1]->mLevel > generationObject->mLevel + 1)
                        {
                            ++childCount;
                            continue;
                        }
                        ++childCount;
                        generateChildObject(childCount, generationData.mXWorldPos, generationData.mYWorldPos, cellX,
                            cellY, landPointer, landshapeColumn, &generationData);
                    }
                }
            }
        }
    }
}

void CSMWorld::ObjectProcGenTool::placeObjectsNow()
{
    mDocument.getUndoStack().beginMacro("Procedurally generate object references");

    for (int cellX = mCellXSpinBoxCornerA->value(); cellX <= mCellXSpinBoxCornerB->value(); ++cellX)
    {
        for (int cellY = mCellYSpinBoxCornerA->value(); cellY <= mCellYSpinBoxCornerB->value(); ++cellY)
        {
            Log(Debug::Warning) << "Generating objects for cell " << cellX << ", " << cellY;

            for (std::vector<int>::size_type objectCount = 0; objectCount != mGenerationObjects.size(); ++objectCount)
                if (mGenerationObjects[objectCount]->mLevel == 0)
                    generateObjectsForCell(objectCount, cellX, cellY);
        }
    }
    mDocument.getUndoStack().endMacro();
}

// This is a copy of of CSVRender::InstanceMode::quatToEuler
osg::Vec3f CSMWorld::ObjectProcGenTool::quatToEuler(const osg::Quat& rot) const
{
    float x, y, z;
    float test = 2 * (rot.w() * rot.y() + rot.x() * rot.z());

    if (std::abs(test) >= 1.f)
    {
        x = atan2(rot.x(), rot.w());
        y = (test > 0) ? (osg::PI / 2) : (-osg::PI / 2);
        z = 0;
    }
    else
    {
        x = std::atan2(2 * (rot.w() * rot.x() - rot.y() * rot.z()), 1 - 2 * (rot.x() * rot.x() + rot.y() * rot.y()));
        y = std::asin(test);
        z = std::atan2(2 * (rot.w() * rot.z() - rot.x() * rot.y()), 1 - 2 * (rot.y() * rot.y() + rot.z() * rot.z()));
    }

    return osg::Vec3f(-x, -y, -z);
}

// This is a copy of of CSVRender::InstanceMode::eulerToQuat
osg::Quat CSMWorld::ObjectProcGenTool::eulerToQuat(const osg::Vec3f& euler) const
{
    osg::Quat xr = osg::Quat(-euler[0], osg::Vec3f(1, 0, 0));
    osg::Quat yr = osg::Quat(-euler[1], osg::Vec3f(0, 1, 0));
    osg::Quat zr = osg::Quat(-euler[2], osg::Vec3f(0, 0, 1));

    return zr * yr * xr;
}

void CSMWorld::ObjectProcGenTool::placeObject(QVariant landPointer, int landshapeColumn, int originalCellX,
    int originalCellY, const GenerationData& generationData)
{
    ++mRefNum;
    CSMWorld::IdTable& referencesTable
        = dynamic_cast<CSMWorld::IdTable&>(*mDocument.getData().getTableModel(CSMWorld::UniversalId::Type_References));
    CSMWorld::IdTable& landTable
        = dynamic_cast<CSMWorld::IdTable&>(*mDocument.getData().getTableModel(CSMWorld::UniversalId::Type_Land));

    const float cellSize = ESM::Land::REAL_SIZE;
    const int landSize = ESM::Land::LAND_SIZE;

    const float xd = static_cast<float>(generationData.mXWorldPos * (landSize - 1) / cellSize);
    const float yd = static_cast<float>(generationData.mYWorldPos * (landSize - 1) / cellSize);
    int x = std::floor(xd);
    int y = std::floor(yd);
    float xFloatDifference = xd - x;
    float yFloatDifference = yd - y;

    int cellX = std::floor(static_cast<float>(x) / (landSize - 1));
    int cellY = std::floor(static_cast<float>(y) / (landSize - 1));
    std::string cellId(CSMWorld::CellCoordinates::generateId(cellX, cellY));

    // Calculate local vertex coordinate from global vertex coordinate
    int localX(x - cellX * (landSize - 1));
    int localY(y - cellY * (landSize - 1));

    if (cellX != originalCellX || cellY != originalCellY) // If the random XY-shifting causes a cell change
    {
        landPointer = landTable.data(landTable.getModelIndex(cellId, landshapeColumn));
    }

    float zWorldPos = landPointer.value<QVector<float>>()[localY * landSize + localX];

    if (zWorldPos < generationData.mMinZHeight || zWorldPos > generationData.mMaxZHeight)
        return;

    // These are used to interpolate correct height and slope
    float zWorldPosXPlus1 = zWorldPos;
    float zWorldPosYPlus1 = zWorldPos;
    float zWorldPosXPlus1YPlus1 = zWorldPos;

    if (localX < landSize - 1)
        zWorldPosXPlus1 = landPointer.value<QVector<float>>()[localY * landSize + localX + 1];
    else
    {
        std::string rightCellId(CSMWorld::CellCoordinates::generateId(cellX + 1, cellY));
        const CSMWorld::LandHeightsColumn::DataType rightLandPointer
            = landTable.data(landTable.getModelIndex(rightCellId, landshapeColumn))
                  .value<CSMWorld::LandHeightsColumn::DataType>();
        zWorldPosXPlus1 = rightLandPointer[localY * landSize + 1];
    }
    if (localY < landSize - 1)
        zWorldPosYPlus1 = landPointer.value<QVector<float>>()[(localY + 1) * landSize + localX];
    else
    {
        std::string downCellId(CSMWorld::CellCoordinates::generateId(cellX, cellY + 1));
        const CSMWorld::LandHeightsColumn::DataType downLandPointer
            = landTable.data(landTable.getModelIndex(downCellId, landshapeColumn))
                  .value<CSMWorld::LandHeightsColumn::DataType>();
        zWorldPosYPlus1 = downLandPointer[localX + 1];
    }
    if (localX < landSize - 1 && localY < landSize - 1)
        zWorldPosXPlus1YPlus1 = landPointer.value<QVector<float>>()[(localY + 1) * landSize + localX + 1];
    else if (localY < landSize - 1)
    {
        std::string rightCellId(CSMWorld::CellCoordinates::generateId(cellX + 1, cellY));
        const CSMWorld::LandHeightsColumn::DataType rightLandPointer
            = landTable.data(landTable.getModelIndex(rightCellId, landshapeColumn))
                  .value<CSMWorld::LandHeightsColumn::DataType>();
        zWorldPosXPlus1YPlus1 = rightLandPointer[localY * landSize + 1];
    }
    else if (localX < landSize - 1)
    {
        std::string downCellId(CSMWorld::CellCoordinates::generateId(cellX, cellY + 1));
        const CSMWorld::LandHeightsColumn::DataType downLandPointer
            = landTable.data(landTable.getModelIndex(downCellId, landshapeColumn))
                  .value<CSMWorld::LandHeightsColumn::DataType>();
        zWorldPosXPlus1YPlus1 = downLandPointer[localX + 1];
    }
    else
    {
        std::string downRightCellId(CSMWorld::CellCoordinates::generateId(cellX + 1, cellY + 1));
        const CSMWorld::LandHeightsColumn::DataType downRightLandPointer
            = landTable.data(landTable.getModelIndex(downRightCellId, landshapeColumn))
                  .value<CSMWorld::LandHeightsColumn::DataType>();
        zWorldPosXPlus1YPlus1 = downRightLandPointer[0];
    }

    // Bilinear interpolation of height
    float xInterpolateWhenY0 = zWorldPosXPlus1 * xFloatDifference + zWorldPos * (1 - xFloatDifference);
    float xInterpolateWhenY1 = zWorldPosXPlus1YPlus1 * xFloatDifference + zWorldPosYPlus1 * (1 - xFloatDifference);
    float finalInterpolation = xInterpolateWhenY1 * yFloatDifference + xInterpolateWhenY0 * (1 - yFloatDifference);

    float cellSizeToLandSize = cellSize / landSize;

    // Average slope
    float xSlopeWhenY0 = zWorldPosXPlus1 - zWorldPos;
    float xSlopeWhenY1 = zWorldPosXPlus1YPlus1 - zWorldPosYPlus1;
    float ySlopeWhenX0 = zWorldPosYPlus1 - zWorldPos;
    float ySlopeWhenX1 = zWorldPosXPlus1YPlus1 - zWorldPosXPlus1;
    float xSlope = (xSlopeWhenY0 + xSlopeWhenY1) / 2;
    float ySlope = (ySlopeWhenX0 + ySlopeWhenX1) / 2;
    float xAngleInDegrees = std::abs(std::atan(xSlope / cellSizeToLandSize) * (180 / osg::PI));
    float yAngleInDegrees = std::abs(std::atan(ySlope / cellSizeToLandSize) * (180 / osg::PI));

    if (xAngleInDegrees < generationData.mMinimumSlope || yAngleInDegrees < generationData.mMinimumSlope)
        return;
    if (xAngleInDegrees > generationData.mMaximumSlope || yAngleInDegrees > generationData.mMaximumSlope)
        return;

    // Quat rotation code is modified from CSVRender::InstanceMode::drag.
    osg::Quat rotationX
        = osg::Quat(-std::atan(xSlope / cellSizeToLandSize) * generationData.mFollowLandShapeFactor, osg::Y_AXIS);
    osg::Quat rotationY
        = osg::Quat(std::atan(ySlope / cellSizeToLandSize) * generationData.mFollowLandShapeFactor, osg::X_AXIS);
    osg::Quat currentRot
        = eulerToQuat(osg::Vec3f(generationData.mXRotation, generationData.mYRotation, generationData.mZRotation));
    osg::Quat combined = currentRot * rotationY;
    combined *= rotationX;
    osg::Vec3f euler = quatToEuler(combined);
    float newXRot(0.0f);
    float newYRot(0.0f);
    float newZRot(0.0f);
    if (!euler.isNaN())
    {
        newXRot = euler.x();
        newYRot = euler.y();
        newZRot = euler.z();
    }

    std::unique_ptr<CSMWorld::CreateCommand> createCommand(
        new CSMWorld::CreateCommand(referencesTable, mDocument.getData().getReferences().getNewId()));

    createCommand->addValue(
        referencesTable.findColumnIndex(CSMWorld::Columns::ColumnId_Cell), QString::fromStdString(cellId));
    createCommand->addValue(
        referencesTable.findColumnIndex(CSMWorld::Columns::ColumnId_PositionXPos), generationData.mXWorldPos);
    createCommand->addValue(
        referencesTable.findColumnIndex(CSMWorld::Columns::ColumnId_PositionYPos), generationData.mYWorldPos);
    createCommand->addValue(referencesTable.findColumnIndex(CSMWorld::Columns::ColumnId_PositionZPos),
        finalInterpolation + generationData.mZDisplacement);
    createCommand->addValue(
        referencesTable.findColumnIndex(CSMWorld::Columns::ColumnId_PositionXRot), osg::RadiansToDegrees(newXRot));
    createCommand->addValue(
        referencesTable.findColumnIndex(CSMWorld::Columns::ColumnId_PositionYRot), osg::RadiansToDegrees(newYRot));
    createCommand->addValue(
        referencesTable.findColumnIndex(CSMWorld::Columns::ColumnId_PositionZRot), osg::RadiansToDegrees(newZRot));
    createCommand->addValue(
        referencesTable.findColumnIndex(CSMWorld::Columns::ColumnId_ReferenceableId), generationData.mObjectId);
    createCommand->addValue(referencesTable.findColumnIndex(CSMWorld::Columns::ColumnId_RefNum), mRefNum);
    createCommand->addValue(referencesTable.findColumnIndex(CSMWorld::Columns::ColumnId_Scale), generationData.mScale);

    mDocument.getUndoStack().push(createCommand.release());
}

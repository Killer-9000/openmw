#include "objectprocgentool.hpp"

#include <random>
#include <fstream>
#include <cmath>

#include <QWidget>
#include <QLabel>
#include <QSpinBox>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QGroupBox>
#include <QUndoStack>
#include <QPushButton>
#include <QComboBox>
#include <QFileDialog>

#include <boost/algorithm/string.hpp>
#include <boost/lexical_cast.hpp>

#include <components/debug/debuglog.hpp>

#include "../doc/document.hpp"
#include "../world/idtable.hpp"
#include "columnbase.hpp"
#include "commandmacro.hpp"
#include "commands.hpp"
#include "cellcoordinates.hpp"

CSMWorld::ObjectProcGenTool::ObjectProcGenTool(CSMDoc::Document& document, QWidget* parent) : QWidget(parent, Qt::Window)
    , mDocument(document), mRefNum (0)
{
    createInterface();

    QHBoxLayout *layout = new QHBoxLayout;
    layout->addWidget(mSpinBoxGroup);
    setLayout(layout);

    connect(mActionButton, SIGNAL(clicked()), this, SLOT(placeObjectsNow()));
    connect(mNewGenerationObjectButton, SIGNAL(clicked()), this, SLOT(createNewGenerationObject()));
    connect(mDeleteGenerationObjectButton, SIGNAL(clicked()), this, SLOT(deleteGenerationObject()));
    connect(mLoadGenerationSettingsButton, SIGNAL(clicked()), this, SLOT(loadGenerationSettings()));
    connect(mSaveGenerationSettingsButton, SIGNAL(clicked()), this, SLOT(saveGenerationSettings()));
}

CSMWorld::ObjectProcGenTool::~ObjectProcGenTool()
{
}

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
    QHBoxLayout *deleteNewButtonsLayout = new QHBoxLayout;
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

    QGroupBox* generatedObjectsGroupBox; //layout holding all generation objects
    generatedObjectsGroupBox = new QGroupBox;
    generatedObjectsGroupBox->setObjectName("generatedObjectsGroupBox");
    generatedObjectsGroupBox->setStyleSheet("QGroupBox#generatedObjectsGroupBox {margin: 0px;padding: 0px; border: 0px;}");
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

bool CSMWorld::ObjectProcGenTool::terrainTextureIsAlreadyInList(QAbstractItemModel* model, int terrainNum)
{
    for(int row = 0; row < model->rowCount(); ++row)
    {
        QModelIndex index = model->index(row, 0);
        std::string storedTerrainId = model->data(index).toString().toStdString();
        std::size_t hashlocation = storedTerrainId.find("#");
        int storedTerrainNum = stoi(storedTerrainId.substr(hashlocation + 1)) + 1;
        if(terrainNum == storedTerrainNum) return true;
    }
    return false;
}

void CSMWorld::ObjectProcGenTool::createNewGenerationObject()
{
    QGroupBox* generatedObjectGroupBox; //layout holding single generation object
    QHBoxLayout* generatedObjectGroupBoxLayout; //layout holding single generation object
    generatedObjectGroupBox = new QGroupBox;
    generatedObjectGroupBoxLayout = new QHBoxLayout;

    generatedObjectGroupBoxLayout->setSpacing(0);
    generatedObjectGroupBoxLayout->setContentsMargins(0, 0, 0, 0);

    generatedObjectGroupBox->setObjectName("generatedObjectGroupBox");
    generatedObjectGroupBox->setStyleSheet("QGroupBox#generatedObjectGroupBox {padding: 0px; margin: 0px;border: 0px;}");
    generatedObjectGroupBox->adjustSize();

    ProceduralGenerationObject generationObject;

    /*QComboBox* objectName;
    QDoubleSpinBox* objectChanceSpinBox;
    QComboBox* generatedObjectTerrainTexType;
    QDoubleSpinBox* followLandShapeFactor;
    QCheckBox* randomZRotationCheckBox;
    QDoubleSpinBox* randomRotation;
    QSpinBox* randomDisplacement;
    QSpinBox* zDisplacement;
    QSpinBox* minZHeight;
    QSpinBox* maxZHeight;
    QSpinBox* minimumSlope;
    QSpinBox* maximumSlope;
    QDoubleSpinBox* minScale;
    QDoubleSpinBox* maxScale;
    QSpinBox* patchSizeMin;
    QSpinBox* patchSizeMax;*/

    generationObject.objectNameList = new QComboBox(this);
    CSMWorld::IdTable& referenceablesTable = dynamic_cast<CSMWorld::IdTable&> (
        *mDocument.getData().getTableModel (CSMWorld::UniversalId::Type_Referenceables));
    for (int j = 0; j < referenceablesTable.rowCount(); ++j)
    {
        generationObject.objectNameList->addItem(QString::fromStdString(referenceablesTable.getId(j)));
    }

    QLabel* chanceLabel;
    chanceLabel = new QLabel(tr("%"));
    generationObject.probability = new QDoubleSpinBox;
    generationObject.probability->setRange(0.f, 1.f);
    generationObject.probability->setSingleStep(0.1f);
    generationObject.probability->setValue(0.7f);
    generationObject.probability->setDecimals(5);

    QLabel* ltexLabel;
    ltexLabel = new QLabel(tr("Tex:"));
    generationObject.textureList = new QComboBox;
    CSMWorld::IdTable& ltexTable = dynamic_cast<CSMWorld::IdTable&> (
        *mDocument.getData().getTableModel (CSMWorld::UniversalId::Type_LandTextures));
    for (int j = 0; j < ltexTable.rowCount(); ++j)
    {
        std::string terrainId = ltexTable.getId(j);
        std::size_t hashlocation = terrainId.find("#");
        int terrainNum = stoi(terrainId.substr(hashlocation + 1)) + 1;
        QAbstractItemModel* model = generationObject.textureList->model();
        if (terrainTextureIsAlreadyInList(model, terrainNum))
            continue;

        generationObject.textureList->addItem(QString::fromStdString(ltexTable.getId(j).substr(hashlocation)));
    }

    QLabel* followLandShapeLabel;
    followLandShapeLabel = new QLabel(tr("Rotate to land shape factor:"));
    generationObject.followLandShapeFactor = new QDoubleSpinBox;
    generationObject.followLandShapeFactor->setDecimals(2);
    generationObject.followLandShapeFactor->setRange(-3.00f, 3.00f); //1.0f makes object point to normal direction
    generationObject.followLandShapeFactor->setValue(0.25f);

    generationObject.randomZRotation = new QCheckBox("Random z-rotation", this);
    generationObject.randomZRotation->setChecked(true);

    QLabel* randomRotationLabel;
    randomRotationLabel = new QLabel(tr("Random xy-rotation"));
    generationObject.randomXYRotation = new QDoubleSpinBox;
    generationObject.randomXYRotation->setDecimals(2);
    generationObject.randomXYRotation->setRange(0.00f, 3.12f); //radians
    generationObject.randomXYRotation->setValue(0.08f);

    QLabel* randomDisplacementLabel;
    randomDisplacementLabel = new QLabel(tr("Random displacement:"));
    generationObject.randomXYDisplacement = new QSpinBox;
    generationObject.randomXYDisplacement->setRange(0, 99999999); //in worldspace units
    generationObject.randomXYDisplacement->setValue(500);

    QLabel* zDisplacementLabel;
    zDisplacementLabel = new QLabel(tr("Z displacement:"));
    generationObject.zDisplacement = new QSpinBox;
    generationObject.zDisplacement->setRange(-99999999, 99999999); //in worldspace units
    generationObject.zDisplacement->setValue(0);

    QLabel* minZHeightLabel;
    minZHeightLabel = new QLabel(tr("Min Z:"));
    generationObject.minimumZHeight =  new QSpinBox;
    generationObject.minimumZHeight->setRange(-99999999, 99999999);
    generationObject.minimumZHeight->setValue(-100000);

    QLabel* maxZHeightLabel;
    maxZHeightLabel = new QLabel(tr("Max Z:"));
    generationObject.maximumZHeight = new QSpinBox;
    generationObject.maximumZHeight->setRange(-99999999, 99999999);
    generationObject.maximumZHeight->setValue(100000);

    QLabel* minimumSlopeLabel;
    minimumSlopeLabel = new QLabel(tr("Minimum slope:"));
    generationObject.minimumSlope = new QSpinBox;
    generationObject.minimumSlope->setRange(0, 360);
    generationObject.minimumSlope->setValue(0);

    QLabel* maximumSlopeLabel;
    maximumSlopeLabel = new QLabel(tr("Maximum slope:"));
    generationObject.maximumSlope = new QSpinBox;
    generationObject.maximumSlope->setRange(0, 360);
    generationObject.maximumSlope->setValue(360);

    QLabel* minScaleLabel;
    minScaleLabel = new QLabel(tr("Min scale:"));
    generationObject.minimumScale = new QDoubleSpinBox;
    generationObject.minimumScale->setDecimals(2);
    generationObject.minimumScale->setRange(0.00f, 2.00f);
    generationObject.minimumScale->setValue(1.00f);

    QLabel* maxScaleLabel;
    maxScaleLabel = new QLabel(tr("Max scale:"));
    generationObject.maximumScale = new QDoubleSpinBox;
    generationObject.maximumScale->setDecimals(2);
    generationObject.maximumScale->setRange(0.00f, 2.00f);
    generationObject.maximumScale->setValue(1.00f);

    QLabel* patchSizeMinLabel;
    patchSizeMinLabel = new QLabel(tr("Patch size min:"));
    generationObject.minimumPatchSize = new QSpinBox;
    generationObject.minimumPatchSize->setRange(0, 99999999);
    generationObject.minimumPatchSize->setValue(1);

    QLabel* patchSizeMaxLabel;
    patchSizeMaxLabel = new QLabel(tr("Patch size max:"));
    generationObject.maximumPatchSize = new QSpinBox;
    generationObject.maximumPatchSize->setRange(0, 99999999);
    generationObject.maximumPatchSize->setValue(1);

    generatedObjectGroupBoxLayout->addWidget(generationObject.objectNameList);
    generatedObjectGroupBoxLayout->addWidget(chanceLabel);
    generatedObjectGroupBoxLayout->addWidget(generationObject.probability);
    generatedObjectGroupBoxLayout->addWidget(ltexLabel);
    generatedObjectGroupBoxLayout->addWidget(generationObject.textureList);
    generatedObjectGroupBoxLayout->addWidget(generationObject.randomZRotation);
    generatedObjectGroupBoxLayout->addWidget(randomRotationLabel);
    generatedObjectGroupBoxLayout->addWidget(generationObject.randomXYRotation);
    generatedObjectGroupBoxLayout->addWidget(randomDisplacementLabel);
    generatedObjectGroupBoxLayout->addWidget(generationObject.randomXYDisplacement);
    generatedObjectGroupBoxLayout->addWidget(zDisplacementLabel);
    generatedObjectGroupBoxLayout->addWidget(generationObject.zDisplacement);
    generatedObjectGroupBoxLayout->addWidget(minZHeightLabel);
    generatedObjectGroupBoxLayout->addWidget(generationObject.minimumZHeight);
    generatedObjectGroupBoxLayout->addWidget(maxZHeightLabel);
    generatedObjectGroupBoxLayout->addWidget(generationObject.maximumZHeight);
    generatedObjectGroupBoxLayout->addWidget(followLandShapeLabel);
    generatedObjectGroupBoxLayout->addWidget(generationObject.followLandShapeFactor);
    generatedObjectGroupBoxLayout->addWidget(minimumSlopeLabel);
    generatedObjectGroupBoxLayout->addWidget(generationObject.minimumSlope);
    generatedObjectGroupBoxLayout->addWidget(maximumSlopeLabel);
    generatedObjectGroupBoxLayout->addWidget(generationObject.maximumSlope);
    generatedObjectGroupBoxLayout->addWidget(minScaleLabel);
    generatedObjectGroupBoxLayout->addWidget(generationObject.minimumScale);
    generatedObjectGroupBoxLayout->addWidget(maxScaleLabel);
    generatedObjectGroupBoxLayout->addWidget(generationObject.maximumScale);
    generatedObjectGroupBoxLayout->addWidget(patchSizeMinLabel);
    generatedObjectGroupBoxLayout->addWidget(generationObject.minimumPatchSize);
    generatedObjectGroupBoxLayout->addWidget(patchSizeMaxLabel);
    generatedObjectGroupBoxLayout->addWidget(generationObject.maximumPatchSize);

    generatedObjectGroupBox->setLayout(generatedObjectGroupBoxLayout);
    mGeneratedObjectsLayout->addWidget(generatedObjectGroupBox);

    mGenerationObjects.emplace_back(generationObject);
}

void CSMWorld::ObjectProcGenTool::deleteGenerationObject()
{
    if(mGenerationObjects.size() > 1)
    {
        QWidget *toBeDeleted;
        if ((toBeDeleted = mGeneratedObjectsLayout->takeAt(mGeneratedObjectsLayout->count() - 1)->widget()) != 0)
            delete toBeDeleted;

        mGenerationObjects.pop_back();
    }
}

void CSMWorld::ObjectProcGenTool::loadGenerationSettings()
{
    QString fileName = QFileDialog::getOpenFileName(this, tr("Open Procedural Generation Data"), "", tr("Data files (*.*)"));
    std::ifstream settingsFile (fileName.toUtf8().constData());
    std::string line;
    long unsigned int objectCount = 0;

    if (settingsFile.is_open())
    {
        while(!settingsFile.eof() && !settingsFile.fail())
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

            std::string setting = line.substr(i, (settingEnd-i));
            boost::algorithm::trim(setting);

            size_t valueBegin = settingEnd+1;
            std::string value = line.substr(valueBegin);
            boost::algorithm::trim(value);

            if(mGenerationObjects.size() <= objectCount) createNewGenerationObject();
            ProceduralGenerationObject* generationObject = &mGenerationObjects[objectCount];

            if (setting == "objectName")
            {
                int index = generationObject->objectNameList->findText(QString::fromStdString(value));
                generationObject->objectNameList->setCurrentIndex(index);
            }

            if (setting == "objectSpawnChance")
            {
                generationObject->probability->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "terrainTextureId")
            {
                int index = generationObject->textureList->findText(QString::fromStdString(value));
                generationObject->textureList->setCurrentIndex(index);
            }

            if (setting == "randomZRotation")
            {
                generationObject->randomZRotation->setChecked(boost::lexical_cast<bool>(value));
            }

            if (setting == "randomXYRotation")
            {
                generationObject->randomXYRotation->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "randomDisplacement")
            {
                generationObject->randomXYDisplacement->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "zDisplacement")
            {
                generationObject->zDisplacement->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "minZHeight")
            {
                generationObject->minimumZHeight->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "maxZHeight")
            {
                generationObject->maximumZHeight->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "followLandShapeFactor")
            {
                generationObject->followLandShapeFactor->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "minimumSlope")
            {
                generationObject->minimumSlope->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "maximumSlope")
            {
                generationObject->maximumSlope->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "minScale")
            {
                generationObject->minimumScale->setValue(boost::lexical_cast<double>(value));
            }

            if (setting == "maxScale")
            {
                generationObject->maximumScale->setValue(boost::lexical_cast<double>(value));

            }
            if (setting == "patchSizeMin")
            {
                generationObject->minimumPatchSize->setValue(boost::lexical_cast<double>(value));
            }
            if (setting == "patchSizeMax")
            {
                generationObject->maximumPatchSize->setValue(boost::lexical_cast<double>(value));
            }
        }
    }
    settingsFile.close();
}

void CSMWorld::ObjectProcGenTool::saveGenerationSettings()
{
    std::ofstream settingsFile;
    settingsFile.open ("procgendata.txt");
    settingsFile << "# This file was saved in OpenCS, and holds settings for procedurally generated objects. \n";
    for(auto const& generationObject : mGenerationObjects)
    {
        settingsFile << "# Id of object \n";
        settingsFile << "objectName = " << generationObject.objectNameList->currentText().toUtf8().constData() << "\n";
        settingsFile << "# Spawn chance of object, float, min 0.0, max 1.0 \n";
        settingsFile << "objectSpawnChance = " << generationObject.probability->value() << "\n";
        settingsFile << "# Id of the suitable terrain texture \n";
        settingsFile << "terrainTextureId = " <<  generationObject.textureList->currentText().toUtf8().constData() << "\n";
        settingsFile << "# Random Z rotation (bool). \n";
        settingsFile << "randomZRotation = " << generationObject.randomZRotation->isChecked() << "\n";
        settingsFile << "# Random X and Y rotation (in radians). Randomized for + and -, therefore the value here should be halved. \n";
        settingsFile << "randomXYRotation = " <<  generationObject.randomXYRotation->value() << "\n";
        settingsFile << "# Random displacement. Randomized for + and -, therefore the value here should be halved. \n";
        settingsFile << "randomDisplacement = " <<  generationObject.randomXYDisplacement->value() << "\n";
        settingsFile << "# Fixed Z displacement, used to push object into ground or vice versa. \n";
        settingsFile << "zDisplacement = " <<  generationObject.zDisplacement->value() << "\n";
        settingsFile << "# Minimum Z-level that is allowed for generation, e.g. waterlevel (z = 0.0). \n";
        settingsFile << "minZHeight = " <<  generationObject.minimumZHeight->value() << "\n";
        settingsFile << "# Maximum Z-level that is allowed for generation, e.g. waterlevel (z = 0.0). \n";
        settingsFile << "maxZHeight = " <<  generationObject.maximumZHeight->value() << "\n";
        settingsFile << "# Used to control object leaning towards downhill. Value 0.0 is vertical, value of 1.0 is normal to ground. \n";
        settingsFile << "# Values above 1.0 are leaning more towards horizontal. \n";
        settingsFile << "followLandShapeFactor = " << generationObject.followLandShapeFactor->value() << "\n";
        settingsFile << "# Minimum terrain slope (in degrees). \n";
        settingsFile << "minimumSlope = " << generationObject.minimumSlope->value() << "\n";
        settingsFile << "# Maximum terrain slope (in degrees). \n";
        settingsFile << "maximumSlope = " << generationObject.maximumSlope->value() << "\n";
        settingsFile << "# Minimum scale of object. \n";
        settingsFile << "minScale = " << generationObject.minimumScale->value() << "\n";
        settingsFile << "# Maximum scale of object. \n";
        settingsFile << "maxScale = " <<  generationObject.maximumScale->value() << "\n";
        settingsFile << "# Patch size min (instances per spawn group). \n";
        settingsFile << "patchSizeMin = " <<  generationObject.minimumPatchSize->value() << "\n";
        settingsFile << "# Patch size max (instances per spawn group). \n";
        settingsFile << "patchSizeMax = " << generationObject.maximumPatchSize->value() << "\n";
        settingsFile << "# END OF THE RECORD \n";
        settingsFile << "endRecord" << "\n";
        settingsFile << "\n";
    }
    settingsFile.close();
}

void CSMWorld::ObjectProcGenTool::placeObjectsNow()
{
    const float cellSizeToLandtextureSize = ESM::Land::REAL_SIZE / ESM::Land::LAND_TEXTURE_SIZE;
    const float landTextureSize = 16.0f;

    std::random_device rd;
    std::mt19937 mt(rd());
    std::uniform_real_distribution<double> distZeroToOne(0.0, 1.0);
    const float textureXOffset = 0.75f; //+0.25f textureOffset + 0.5f spawn middle of texture
    const float textureYOffset = 0.25f; //-0.25f textureOffset + 0.5f spawn middle of texture

    CSMWorld::IdTable& landTable = dynamic_cast<CSMWorld::IdTable&> (
        *mDocument.getData().getTableModel (CSMWorld::UniversalId::Type_Land));
    int textureColumn = landTable.findColumnIndex(CSMWorld::Columns::ColumnId_LandTexturesIndex);

    mDocument.getUndoStack().beginMacro ("Procedurally generate object references");

    int landshapeColumn = landTable.findColumnIndex(CSMWorld::Columns::ColumnId_LandHeightsIndex);
    for (int cellX = mCellXSpinBoxCornerA->value(); cellX <= mCellXSpinBoxCornerB->value(); ++cellX)
    {
        for (int cellY = mCellYSpinBoxCornerA->value(); cellY <= mCellYSpinBoxCornerB->value(); ++cellY)
        {
            Log(Debug::Warning) << "Generating objects for cell " << cellX << ", " << cellY;
            std::string cellId (CSMWorld::CellCoordinates::generateId(cellX, cellY));
            CSMWorld::LandTexturesColumn::DataType landTexPointer = landTable.data(landTable.getModelIndex(cellId, textureColumn)).value<CSMWorld::LandTexturesColumn::DataType>();

            for(std::vector<int>::size_type objectCount = 0; objectCount != mGenerationObjects.size(); objectCount++)
            {
                ProceduralGenerationObject* generationObject = &mGenerationObjects[objectCount];

                std::uniform_real_distribution<double> distZRotation(-3.12 * generationObject->randomZRotation->isChecked(), 3.12 * generationObject->randomZRotation->isChecked());
                std::uniform_real_distribution<double> distXAndYRotation(-generationObject->randomXYRotation->value(), generationObject->randomXYRotation->value());
                std::uniform_real_distribution<double> distScales(generationObject->minimumScale->value(), generationObject->maximumScale->value());
                std::uniform_int_distribution<int> distDisplacement(-generationObject->randomXYDisplacement->value(), generationObject->randomXYDisplacement->value());
                std::size_t hashlocation = generationObject->textureList->currentText().toStdString().find("#");

                //Calculate land height, similar method is in CSVRender::TerrainSelection::calculateLandHeight
                QVariant landPointer = landTable.data(landTable.getModelIndex(cellId, landshapeColumn));

                for (int xInCell = 0; xInCell < landTextureSize; ++xInCell)
                {
                    for (int yInCell = 0; yInCell < landTextureSize; ++yInCell)
                    {
                        if(landTexPointer[yInCell * landTextureSize + xInCell] != stoi(generationObject->textureList->currentText().toStdString().substr (hashlocation+1))+1)
                            continue;

                        if (distZeroToOne(mt) < generationObject->probability->value())
                        {
                            int patchSize = generationObject->minimumPatchSize->value() + distZeroToOne(mt) * generationObject->maximumPatchSize->value();
                            for (int patchCounter = 0; patchCounter < patchSize ; ++patchCounter)
                            {
                                double angleOfDisplacement = distZeroToOne(mt) * osg::PI * 2;
                                double displacement = distDisplacement(mt);
                                double xDisplacement = sin(angleOfDisplacement) * displacement;
                                double yDisplacement = cos(angleOfDisplacement) * displacement;

                                float scale = 1.0f;
                                if (generationObject->maximumScale->value() - generationObject->minimumScale->value() >= 0.01f)
                                    scale = distScales(mt);

                                GenerationData generationData;

                                generationData.objectId = generationObject->objectNameList->currentText();
                                generationData.xWorldPos = cellSizeToLandtextureSize * (cellX * landTextureSize + xInCell + textureXOffset) + xDisplacement;
                                generationData.yWorldPos = cellSizeToLandtextureSize * (cellY * landTextureSize + yInCell + textureYOffset) + yDisplacement;
                                generationData.xRotation = distXAndYRotation(mt);
                                generationData.yRotation = distXAndYRotation(mt);
                                generationData.zRotation = distZRotation(mt);
                                generationData.followLandShapeFactor = generationObject->followLandShapeFactor->value();
                                generationData.zDisplacement = generationObject->zDisplacement->value();
                                generationData.minZHeight = generationObject->minimumZHeight->value();
                                generationData.maxZHeight =generationObject->maximumZHeight->value();
                                generationData.minimumSlope = generationObject->minimumSlope->value();
                                generationData.maximumSlope =generationObject->maximumSlope->value();
                                generationData.scale = scale;

                                placeObject(landPointer, landshapeColumn, cellX, cellY, generationData);
                            }
                        }
                    }
                }
            }
        }
    }
    mDocument.getUndoStack().endMacro ();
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
    osg::Quat xr = osg::Quat(-euler[0], osg::Vec3f(1,0,0));
    osg::Quat yr = osg::Quat(-euler[1], osg::Vec3f(0,1,0));
    osg::Quat zr = osg::Quat(-euler[2], osg::Vec3f(0,0,1));

    return zr * yr * xr;
}

void CSMWorld::ObjectProcGenTool::placeObject(QVariant landPointer, int landshapeColumn, int originalCellX, int originalCellY, const GenerationData& generationData)
{
    ++mRefNum;
    CSMWorld::IdTable& referencesTable = dynamic_cast<CSMWorld::IdTable&> (
        *mDocument.getData().getTableModel (CSMWorld::UniversalId::Type_References));
    CSMWorld::IdTable& landTable = dynamic_cast<CSMWorld::IdTable&> (
        *mDocument.getData().getTableModel (CSMWorld::UniversalId::Type_Land));

    const float cellSize = ESM::Land::REAL_SIZE;
    const int landSize = ESM::Land::LAND_SIZE;

    const float xd = static_cast<float>(generationData.xWorldPos * (landSize - 1) / cellSize);
    const float yd = static_cast<float>(generationData.yWorldPos * (landSize - 1) / cellSize);
    int x = std::floor(xd);
    int y = std::floor(yd);
    float xFloatDifference = xd - x;
    float yFloatDifference = yd - y;

    int cellX = std::floor(static_cast<float>(x) / (landSize - 1));
    int cellY = std::floor(static_cast<float>(y) / (landSize - 1));
    std::string cellId (CSMWorld::CellCoordinates::generateId(cellX, cellY));

    //Calculate local vertex coordinate from global vertex coordinate
    int localX (x - cellX * (landSize - 1));
    int localY (y - cellY * (landSize - 1));

    if (cellX != originalCellX || cellY != originalCellY) // If the random XY-shifting causes a cell change
    {
        landPointer = landTable.data(landTable.getModelIndex(cellId, landshapeColumn));
    }

    float zWorldPos = landPointer.value<QVector<float>>()[localY*landSize + localX];

    if (zWorldPos < generationData.minZHeight || zWorldPos > generationData.maxZHeight ) return;

    //These are used to interpolate correct height and slope
    float zWorldPosXPlus1 = zWorldPos;
    float zWorldPosYPlus1 = zWorldPos;
    float zWorldPosXPlus1YPlus1 = zWorldPos;

    if (localX < landSize - 1) zWorldPosXPlus1 = landPointer.value<QVector<float>>()[localY*landSize + localX + 1];
    else
    {
        std::string rightCellId (CSMWorld::CellCoordinates::generateId(cellX + 1, cellY));
        const CSMWorld::LandHeightsColumn::DataType rightLandPointer = landTable.data(landTable.getModelIndex(rightCellId, landshapeColumn)).value<CSMWorld::LandHeightsColumn::DataType>();
        zWorldPosXPlus1 = rightLandPointer[localY*landSize + 1];
    }
    if (localY < landSize - 1) zWorldPosYPlus1 = landPointer.value<QVector<float>>()[(localY + 1)*landSize + localX];
    else
    {
        std::string downCellId (CSMWorld::CellCoordinates::generateId(cellX, cellY + 1));
        const CSMWorld::LandHeightsColumn::DataType downLandPointer = landTable.data(landTable.getModelIndex(downCellId, landshapeColumn)).value<CSMWorld::LandHeightsColumn::DataType>();
        zWorldPosYPlus1 = downLandPointer[localX + 1];
    }
    if (localX < landSize - 1 && localY < landSize - 1) zWorldPosXPlus1YPlus1 = landPointer.value<QVector<float>>()[(localY + 1)*landSize + localX + 1];
    else if (localY < landSize - 1)
    {
        std::string rightCellId (CSMWorld::CellCoordinates::generateId(cellX + 1, cellY));
        const CSMWorld::LandHeightsColumn::DataType rightLandPointer = landTable.data(landTable.getModelIndex(rightCellId, landshapeColumn)).value<CSMWorld::LandHeightsColumn::DataType>();
        zWorldPosXPlus1YPlus1 = rightLandPointer[localY*landSize + 1];
    }
    else if (localX < landSize - 1)
    {
        std::string downCellId (CSMWorld::CellCoordinates::generateId(cellX, cellY + 1));
        const CSMWorld::LandHeightsColumn::DataType downLandPointer = landTable.data(landTable.getModelIndex(downCellId, landshapeColumn)).value<CSMWorld::LandHeightsColumn::DataType>();
        zWorldPosXPlus1YPlus1 = downLandPointer[localX + 1];
    }
    else
    {
        std::string downRightCellId (CSMWorld::CellCoordinates::generateId(cellX + 1, cellY + 1));
        const CSMWorld::LandHeightsColumn::DataType downRightLandPointer = landTable.data(landTable.getModelIndex(downRightCellId, landshapeColumn)).value<CSMWorld::LandHeightsColumn::DataType>();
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

    if (xAngleInDegrees < generationData.minimumSlope || yAngleInDegrees < generationData.minimumSlope) return;
    if (xAngleInDegrees > generationData.maximumSlope || yAngleInDegrees > generationData.maximumSlope) return;

    //Quat rotation code is modified from CSVRender::InstanceMode::drag.
    osg::Quat rotationX = osg::Quat( -std::atan(xSlope / cellSizeToLandSize) * generationData.followLandShapeFactor , osg::Y_AXIS);
    osg::Quat rotationY = osg::Quat( std::atan(ySlope / cellSizeToLandSize) * generationData.followLandShapeFactor , osg::X_AXIS);
    osg::Quat currentRot = eulerToQuat(osg::Vec3f(generationData.xRotation, generationData.yRotation, generationData.zRotation));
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

    std::unique_ptr<CSMWorld::CreateCommand> createCommand (
        new CSMWorld::CreateCommand (
        referencesTable, mDocument.getData().getReferences().getNewId()));

    createCommand->addValue (referencesTable.findColumnIndex (
        CSMWorld::Columns::ColumnId_Cell), QString::fromStdString (cellId));
    createCommand->addValue (referencesTable.findColumnIndex (
        CSMWorld::Columns::ColumnId_PositionXPos), generationData.xWorldPos );
    createCommand->addValue (referencesTable.findColumnIndex (
        CSMWorld::Columns::ColumnId_PositionYPos), generationData.yWorldPos);
    createCommand->addValue (referencesTable.findColumnIndex (
        CSMWorld::Columns::ColumnId_PositionZPos), finalInterpolation + generationData.zDisplacement);
    createCommand->addValue (referencesTable.findColumnIndex (
        CSMWorld::Columns::ColumnId_PositionXRot), osg::RadiansToDegrees(newXRot));
    createCommand->addValue (referencesTable.findColumnIndex (
        CSMWorld::Columns::ColumnId_PositionYRot), osg::RadiansToDegrees(newYRot));
    createCommand->addValue (referencesTable.findColumnIndex (
        CSMWorld::Columns::ColumnId_PositionZRot), osg::RadiansToDegrees(newZRot));
    createCommand->addValue (referencesTable.findColumnIndex (
        CSMWorld::Columns::ColumnId_ReferenceableId),
        generationData.objectId);
    createCommand->addValue (referencesTable.findColumnIndex (
        CSMWorld::Columns::ColumnId_RefNum), mRefNum);
    createCommand->addValue (referencesTable.findColumnIndex (
            CSMWorld::Columns::ColumnId_Scale), generationData.scale);

    mDocument.getUndoStack().push (createCommand.release());
}

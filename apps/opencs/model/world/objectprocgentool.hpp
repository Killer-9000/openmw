#ifndef CSM_WORLD_OBJECTPROCGENTOOL_H
#define CSM_WORLD_OBJECTPROCGENTOOL_H

#include <random>

#include <QObject>
#include <QWidget>
#include <QLabel>
#include <QSpinBox>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QComboBox>

#include <osg/Quat>

#include "../doc/document.hpp"
#include "../world/columnimp.hpp"

#include "cellcoordinates.hpp"

namespace CSMWorld
{
    class ProceduralGenerationObject : public QGroupBox
    {
        Q_OBJECT

        public:
        ProceduralGenerationObject(CSMDoc::Document& document, QWidget* parent = nullptr);
        ~ProceduralGenerationObject();

        QComboBox* mObjectNameList;
        QDoubleSpinBox* mProbability;
        QComboBox* mTextureList;
        QDoubleSpinBox* mFollowLandShapeFactor;
        QCheckBox* mRandomZRotation;
        QDoubleSpinBox* mRandomXYRotation;
        QSpinBox* mRandomXYDisplacement;
        QSpinBox* mZDisplacement;
        QSpinBox* mMinimumZHeight;
        QSpinBox* mMaximumZHeight;
        QSpinBox* mMinimumSlope;
        QSpinBox* mMaximumSlope;
        QDoubleSpinBox* mMinimumScale;
        QDoubleSpinBox* mMaximumScale;
        QSpinBox* mMinimumPatchSize;
        QSpinBox* mMaximumPatchSize;
        int mLevel = 0;
        QCheckBox* mInheritLocation;

        public slots:
        void setLevel(int level);
        void addLevel();
        void removeLevel();

        private:
        QHBoxLayout* mGeneratedObjectGroupBoxLayout;
        QLabel* mLevelLabel;
        void updateLevel();
        bool terrainTextureIsAlreadyInList(QAbstractItemModel* model, int terrainNum);
    };

    class ObjectProcGenTool : public QWidget
    {
        Q_OBJECT

        public:
        ObjectProcGenTool(CSMDoc::Document& document, QWidget* parent = nullptr);
        ~ObjectProcGenTool ();

        private:

        struct GenerationData
        {
            QString mObjectId;
            float mXWorldPos;
            float mYWorldPos;
            float mXRotation;
            float mYRotation;
            float mZRotation;
            float mFollowLandShapeFactor;
            float mZDisplacement;
            float mMinZHeight;
            float mMaxZHeight;
            float mMinimumSlope;
            float mMaximumSlope;
            float mScale;
        };

        void createInterface();
        void placeObject(QVariant landPointer, int landshapeColumn, int originalCellX, int originalCellY, const GenerationData& generationData);
        osg::Vec3f quatToEuler(const osg::Quat& quat) const;
        osg::Quat eulerToQuat(const osg::Vec3f& euler) const;

        CSMDoc::Document& mDocument;
        QGroupBox *mSpinBoxGroup;

        QLabel *mCornerALabel;
        QLabel *mCornerBLabel;
        QSpinBox *mCellXSpinBoxCornerA;
        QSpinBox *mCellYSpinBoxCornerA;
        QSpinBox *mCellXSpinBoxCornerB;
        QSpinBox *mCellYSpinBoxCornerB;

        QPushButton *mDeleteGenerationObjectButton;
        QPushButton *mNewGenerationObjectButton;
        QPushButton *mLoadGenerationSettingsButton;
        QPushButton *mSaveGenerationSettingsButton;
        QPushButton *mActionButton;

        QVBoxLayout *mMainLayout;
        QVBoxLayout *mCellCoordinatesQVBoxLayoutA;
        QVBoxLayout *mCellCoordinatesQVBoxLayoutB;
        QHBoxLayout *mCellCoordinatesQHBoxLayout;
        QVBoxLayout *mGeneratedObjectsLayout; //Layout holding all generated objects

        std::vector<ProceduralGenerationObject*> mGenerationObjects;

        int mRefNum;

        const int landSize {ESM::Land::LAND_SIZE};

        private slots:
        void createNewGenerationObject();
        void deleteGenerationObject();
        void loadGenerationSettings();
        void saveGenerationSettings();
        void generateChildObject(int objectCount, float xWorldPos, float yWorldPos, int cellX, int cellY, QVariant landPointer, int landshapeColumn, GenerationData* parentData);
        void generateObjectsForCell(int objectCount, int cellX, int cellY);
        void placeObjectsNow();
    };
}

#endif

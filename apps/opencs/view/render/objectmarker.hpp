#ifndef OPENCS_VIEW_OBJECT_MARKER_H
#define OPENCS_VIEW_OBJECT_MARKER_H

#include <components/sceneutil/nodecallback.hpp>
#include <osg/PositionAttitudeTransform>
#include <osgUtil/CullVisitor>

#include "object.hpp"

namespace CSVRender
{
    class WorldspaceWidget;

    class ObjectMarkerTag : public ObjectTag
    {
    public:
        ObjectMarkerTag(Object* object, int axis);

        int mAxis;
    };

    class ObjectMarker
    {
        friend class WorldspaceWidget;

        WorldspaceWidget* mWorldspaceWidget;
        Resource::ResourceSystem* mResourceSystem;
        std::vector<std::string> mSelectionHistory;
        osg::ref_ptr<osg::PositionAttitudeTransform> mBaseNode;
        osg::ref_ptr<osg::PositionAttitudeTransform> mRootNode;
        std::pair<std::string, osg::Vec4f> mLastHighlightedNode;
        float mMarkerScale;
        int mSubMode;

        /// Sets up a stateset with properties common to all marker types.
        void setupCommonMarkerState(osg::ref_ptr<osg::Node> node) const;

        ObjectMarker(WorldspaceWidget* worldspaceWidget, Resource::ResourceSystem* resourceSystem);

        static std::unique_ptr<ObjectMarker> create(WorldspaceWidget* widget, Resource::ResourceSystem* resourceSystem)
        {
            return std::unique_ptr<ObjectMarker>(new ObjectMarker(widget, resourceSystem));
        }

    public:
        ObjectMarker(ObjectMarker&) = delete;
        ObjectMarker(ObjectMarker&&) = delete;
        ObjectMarker& operator=(const ObjectMarker&) = delete;
        ObjectMarker& operator=(ObjectMarker&&) = delete;

        void detachMarker();

        bool updateMarker(const std::string& refId);

        void addToSelectionHistory(const std::string& refId, bool update = true);

        void removeFromSelectionHistory(const std::string& refId);

        void updateSelectionMarker(const std::string& refId = std::string());

        void resetMarkerHighlight();

        void updateMarkerHighlight(const std::string_view hitNode = std::string());

        std::string getItemFromHistory(const std::size_t index) const;

        void clearSelectionHistory();

        bool empty() const { return mSelectionHistory.empty(); }

        std::size_t size() const { return mSelectionHistory.size(); }

        void setSubMode(const int subMode);

        void updateScale(const float scale);
    };
}
#endif // OPENCS_VIEW_OBJECT_MARKER_H

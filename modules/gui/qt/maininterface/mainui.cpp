#include "mainui.hpp"

#include <cassert>

#include "maininterface/navigationmodel.hpp"

#include "medialibrary/medialib.hpp"
#include "medialibrary/mlqmltypes.hpp"
#include "medialibrary/mlcustomcover.hpp"
#include "medialibrary/mlalbummodel.hpp"
#include "medialibrary/mlartistmodel.hpp"
#include "medialibrary/mlaudiomodel.hpp"
#include "medialibrary/mlgenremodel.hpp"
#include "medialibrary/mlurlmodel.hpp"
#include "medialibrary/mlmediamodel.hpp"
#include "medialibrary/mlvideomodel.hpp"
#include "medialibrary/mlrecentmediamodel.hpp"
#include "medialibrary/mlrecentvideomodel.hpp"
#include "medialibrary/mlfoldersmodel.hpp"
#include "medialibrary/mlvideogroupsmodel.hpp"
#include "medialibrary/mlvideofoldersmodel.hpp"
#include "medialibrary/mlplaylistlistmodel.hpp"
#include "medialibrary/mlplaylistmodel.hpp"
#include "medialibrary/mlplaylist.hpp"
#include "medialibrary/mlbookmarkmodel.hpp"
#include "medialibrary/rdsubfoldermodel.hpp"
#include "medialibrary/rdconcatmodel.hpp"
#include "medialibrary/rdcollectionmodel.hpp"
#include "medialibrary/rdlibrarystore.hpp"

#include "player/player_controller.hpp"
#include "player/player_controlbar_model.hpp"
#include "player/control_list_model.hpp"
#include "player/control_list_filter.hpp"
#include "player/delay_estimator.hpp"
#include "player/rd_effects.hpp"
#include "player/rd_presets.hpp"
#include "player/rd_seek_thumbnailer.hpp"
#include "player/rd_filter_preview.hpp"
#include "player/rd_waveform.hpp"
#include "player/rd_waveform_item.hpp"
#include "player/rd_subtitle_lift.hpp"
#include "player/rd_osd.hpp"
#include "player/rd_subtitle_timeline.hpp"
#include "player/rd_sub_sync.hpp"
#include "player/rd_subtitle_timeline_item.hpp"
#include "player/rd_now_playing.hpp"
#include "player/rd_up_next.hpp"
#include "dialogs/toolbar/rd_profiles.hpp"
#include "player/rd_media_info.hpp"

#include "dialogs/toolbar/controlbar_profile_model.hpp"
#include "dialogs/toolbar/controlbar_profile.hpp"
#include "dialogs/redesign/hotkeys_model.hpp"
#include "dialogs/redesign/onboarding_helper.hpp"
#include "dialogs/redesign/settings/settings_catalog.hpp"
#include "dialogs/redesign/addsubtitles/add_subtitles.hpp"

#include "playlist/playlist_model.hpp"
#include "playlist/playlist_controller.hpp"

#include "util/brand.hpp"
#include "util/rd_update_check.hpp"
#include "util/csdmenu.hpp"
#include "util/item_key_event_filter.hpp"
#include "util/imageluminanceextractor.hpp"
#include "util/keyhelper.hpp"
#include "style/systempalette.hpp"
#include "style/vlcicons.hpp"
#include "util/navigation_history.hpp"
#include "util/flickable_scroll_handler.hpp"
#include "util/kirigamiwheelhandler.hpp"
#include "util/color_svg_image_provider.hpp"
#include "util/effects_image_provider.hpp"
#include "util/vlcaccess_image_provider.hpp"
#include "util/csdbuttonmodel.hpp"
#include "util/vlctick.hpp"
#include "util/list_selection_model.hpp"
#include "util/ui_notifier.hpp"
#include "util/textureproviderobserver.hpp"
#include "util/textureproviderindirection.hpp"
#include "util/sgmanipulator.hpp"
#include "util/pointingtooltipattached.hpp"
#include "util/accessible_compat_attached.hpp"
#ifdef QT_QUICK_PRIVATE
#include "widgets/native/shadereffectext.hpp"
#else
#warning "Qt Quick private headers are not available, batch rendering will not be applicable in some cases."
#endif

#include "dialogs/help/aboutmodel.hpp"
#include "dialogs/dialogs_provider.hpp"
#include "dialogs/dialogs/dialogmodel.hpp"
#ifdef UPDATE_CHECK
#include "dialogs/help/help.hpp" // UpdateModel
#endif
#include "util/vlchotkeyconverter.hpp"

#include "network/networkmediamodel.hpp"
#include "network/networkdevicemodel.hpp"
#include "network/networksourcesmodel.hpp"
#include "network/addonsmodel.hpp"
#include "network/standardpathmodel.hpp"

#include "menus/qml_menu_wrapper.hpp"
#include "menus/rd_menu_model.hpp"

#include "widgets/native/csdthemeimage.hpp"
#include "widgets/native/navigation_attached.hpp"
#include "widgets/native/viewblockingrectangle.hpp"
#include "widgets/native/rd_eq_curve_item.hpp"
#if QT_VERSION < QT_VERSION_CHECK(6, 4, 0)
#include "widgets/native/doubleclickignoringitem.hpp"
#else
// QQuickItem already ignores double click, starting
// with Qt 6.4.0:
#define DoubleClickIgnoringItem QQuickItem
#endif
#include "widgets/native/roundedcornermask.hpp"
#include "widgets/native/fadingedgemask.hpp"

#include "util/rd_background_queue.hpp"
#include "util/rd_storage.hpp"

#include "videosurface.hpp"
#include "mainctx.hpp"
#ifdef _WIN32
#include "mainctx_win32.hpp"
#endif
#include "mainctx_submodels.hpp"

#include <QElapsedTimer>

#include <cmath>
#include <memory>

#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0) && defined(QT_DECLARATIVE_PRIVATE)
#include <QQuickRenderControl>
#include <QQuickWindow>

// Qt Quick's context matcher of QML shortcuts, exported for QtQuick.Templates (qquickshortcut.cpp)
typedef bool (*ShortcutContextMatcher)(QObject *, Qt::ShortcutContext);
ShortcutContextMatcher qt_quick_shortcut_context_matcher();
void qt_quick_set_shortcut_context_matcher(ShortcutContextMatcher matcher);

namespace {

ShortcutContextMatcher g_qtShortcutContextMatcher = nullptr;

/* redesign: from Qt 6.9, an application-wide QML shortcut only matches inside a visible window.
 * The X11 compositor draws the interface in an offscreen QQuickWindow (QQuickRenderControl) that
 * is never visible, so VLC's global shortcuts (ShortcutExt: Ctrl+P Settings, Ctrl+E, Ctrl+I,
 * Ctrl+L, F11 ...) never fired there. Such a shortcut matches when the window showing its
 * offscreen window is visible, as in Qt 6.8 (redesign/WEB_FIXES_1_NOTES.md) */
bool shortcutContextMatcher(QObject* object, Qt::ShortcutContext context)
{
    if (g_qtShortcutContextMatcher(object, context))
        return true;
    if (context != Qt::ApplicationShortcut)
        return false;
    for (QObject* parent = object; parent; parent = parent->parent())
    {
        if (const auto item = qobject_cast<QQuickItem*>(parent))
        {
            QWindow* shown = item->window() ? QQuickRenderControl::renderWindowFor(item->window())
                                            : nullptr;
            return shown && shown->isVisible();
        }
    }
    return false;
}

} // namespace
#endif

static bool g_qmlTypesAreRegistered = false;
static bool g_qmlTypesClearPending = false;

using  namespace vlc::playlist;

MainUI::MainUI(qt_intf_t *p_intf, MainCtx *mainCtx, QWindow* interfaceWindow,  QObject *parent)
    : QObject(parent)
    , m_intf(p_intf)
    , m_mainCtx(mainCtx)
    , m_interfaceWindow(interfaceWindow)
{
    assert(m_intf);
    assert(m_mainCtx);
    assert(m_interfaceWindow);

    registerQMLTypes();

    // FIXME: Since Qt 6.6, Qt follows a different approach for scrolling. This new approach has
    //        caused a lot of frustration (QTBUG-116388, QTBUG-129948, QTBUG-120038). However,
    //        the previous scrolling behavior was not perfect either, so we have not been opting
    //        in to use the previous behavior. That being said, the new approach broke scrolling
    //        with views that has sections completely, so we don't have any option besides using
    //        the previous scrolling implementation. The new approach (b1766d9), `Flickable:
    //        Proportional wheel scrolling if deceleration is large` tells that the previous
    //        deceleration value was 5000. In this case, we use 10000 instead to not make scrolling
    //        as loose as it was before (which was apparently the main reason of coming up with the
    //        new approach). Setting this environment variable to any value lower than 15000
    //        reportedly (and evidently) brings back the old behavior, and does not continue
    //        using the new approach with the deceleration set (which is what we want to fix
    //        scrolling when there are sections).
    {
        const auto envFlickableWheelDeceleration = "QT_QUICK_FLICKABLE_WHEEL_DECELERATION";
        if (qEnvironmentVariableIsEmpty(envFlickableWheelDeceleration))
            qputenv(envFlickableWheelDeceleration, QByteArrayLiteral("10000"));
    }
}

MainUI::~MainUI()
{
    if (!m_engineBound)
    {
        // If the global engine is dead, we assume no other QML engine exists hence can clear the
        // types. Note that there may be multiple QML engines co-existing, but the global engine
        // is expected to outlive the others.
        clearQMLTypes();
    }
    else
    {
        // The engine is still alive, the types can't be cleared yet
        // Qt 6.8 still references theses types when destroying the QQmlEngine (after the QObject::destroyed signal)
        // we can clear them manually in qt.cpp after the compositor (and the engine) is destroyed
        g_qmlTypesClearPending = true;
    }
}

bool MainUI::setup(QQmlEngine* engine)
{
    m_engineBound = engine;

    if (m_mainCtx->hasMediaLibrary())
    {
        engine->addImageProvider(MLCustomCover::providerId, new MLCustomCover(m_mainCtx->getMediaLibrary()));
    }

#if QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
    engine->addImportPath(":/qt/qml");
#endif

    if (!EffectsImageProvider::instance(engine, engine))
        new EffectsImageProvider(engine);
    engine->addImageProvider(QStringLiteral("svgcolor"), new SVGColorImageImageProvider());
    engine->addImageProvider(QStringLiteral("vlcaccess"), new VLCAccessImageProvider());
    if (m_seekThumbnailer)
        engine->addImageProvider(QLatin1String(RdSeekThumbnailer::providerId), m_seekThumbnailer->createImageProvider());
    if (m_filterPreview)
        engine->addImageProvider(QLatin1String(RdFilterPreview::providerId), m_filterPreview->createImageProvider());
    engine->addImageProvider(EffectsImageProvider::providerId, new EffectsImageProvider());
    engine->addImageProvider(SVGColorImageImageProvider::providerId, new SVGColorImageImageProvider());
    engine->addImageProvider(VLCAccessImageProvider::providerId, new VLCAccessImageProvider());

    m_component  = new QQmlComponent(engine, QStringLiteral("qrc:/qt/qml/VLC/MainInterface/MainInterface.qml"), QQmlComponent::PreferSynchronous, engine);
    if (m_component->isLoading())
    {
        msg_Warn(m_intf, "component is still loading");
    }

    if (m_component->isError())
    {
        for(auto& error: m_component->errors())
            msg_Err(m_intf, "qml loading %s %s:%u", qtu(error.description()), qtu(error.url().toString()), error.line());
#ifdef QT_STATIC
            assert( !"Missing qml modules from qt contribs." );
#else
            msg_Err( m_intf, "Install missing modules using your packaging tool" );
#endif
        return false;
    }

#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0) && defined(QT_DECLARATIVE_PRIVATE)
    // after the QML modules are loaded (QtQuick.Templates installs its own matcher), before the
    // interface creates its shortcuts
    if (qt_quick_shortcut_context_matcher() != &shortcutContextMatcher)
    {
        g_qtShortcutContextMatcher = qt_quick_shortcut_context_matcher();
        qt_quick_set_shortcut_context_matcher(&shortcutContextMatcher);
    }
#endif
    return true;
}

QQuickItem* MainUI::createRootItem()
{
    if (m_rootItem)
        return m_rootItem;

    assert(m_component);

    QObject* rootObject = m_component->create();

    if (m_component->isError())
    {
        for(auto& error: m_component->errors())
            msg_Err(m_intf, "qml loading %s %s:%u", qtu(error.description()), qtu(error.url().toString()), error.line());
        goto end;
    }

    if (rootObject == nullptr)
    {
        msg_Err(m_intf, "unable to create main interface, no root item");
        goto end;
    }
    m_rootItem = qobject_cast<QQuickItem*>(rootObject);
    if (!m_rootItem)
    {
        msg_Err(m_intf, "unexpected type of qml root item");
        goto end;
    }

end:
    delete m_component; // No need to have the component around anymore.
    return m_rootItem;
}

void MainUI::registerQMLTypes()
{
    // redesign: shared by the dialogs and the player blocks below (Auto-sync of a download)
    AddSubtitles* addSubtitles = nullptr;

    // redesign: SlopCone's one background queue (redesign/STORAGE_CLEANUP_NOTES.md). Made first, so
    // it is the first child to go when the interface closes: it stops every job at once and
    // waits for its threads before anything they use goes
    RdBackgroundQueue* background = new RdBackgroundQueue(this);
    RdBackgroundQueue::setInstance(background);
    background->setLogger([intf = m_intf](const QString& line) { msg_Dbg(intf, "%s", qtu(line)); });

    // types of a previous instance whose engine is now destroyed
    clearPendingQMLTypes();
    assert(!g_qmlTypesAreRegistered);

    {
        const char* uri = "VLC.MainInterface";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.MainInterface
        qmlRegisterSingletonInstance<MainCtx>(uri, versionMajor, versionMinor, "MainCtx", m_mainCtx);
        // redesign: brand layer (util/brand.hpp)
        qmlRegisterSingletonInstance<BrandInfo>(uri, versionMajor, versionMinor, "Brand", new BrandInfo(this));
        // redesign: SlopCone's update notice (idle in the vlc profile)
        qmlRegisterSingletonInstance<RdUpdateCheck>(uri, versionMajor, versionMinor, "RdUpdateCheck",
                                                    new RdUpdateCheck(m_intf, this));
        assert(MainCtx::getInstance());
        qmlRegisterTypesAndRevisions<MainCtx>(uri, versionMajor);
#ifdef _WIN32
        assert(dynamic_cast<MainCtxWin32*>(m_mainCtx));
        qmlRegisterAnonymousType<MainCtxWin32>(uri, versionMajor);
#endif
        qmlRegisterTypesAndRevisions<SearchCtx>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<SortCtx>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<SidePanelCtx>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<UINotifier>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<NavigationHistory>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<VideoSurface>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<BaseModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<VLCVarChoiceModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<CSDButton>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<CSDButtonModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<CSDMenu>( uri, versionMajor);
        qmlRegisterTypesAndRevisions<NavigationAttached>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<AboutModel>( uri, versionMajor );
#ifdef UPDATE_CHECK
        qmlRegisterTypesAndRevisions<UpdateModel>( uri, versionMajor );
#endif

        qmlRegisterTypesAndRevisions<NavigationModel>( uri, versionMajor);
        qmlRegisterTypesAndRevisions<NavigationBarContextMenu>( uri, versionMajor );

        // Foreign types:
        qmlRegisterTypesAndRevisions<vlc::QAbstractProxyModelForeign>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<vlc::QWindowForeign>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<vlc::QScreenForeign>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<vlc::QSortFilterProxyModelForeign>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<vlc::QMessageBoxForeign>( uri, versionMajor );

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    {
        const char* uri = "VLC.Dialogs";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.Dialogs
        qmlRegisterTypesAndRevisions<VLCDialog>( uri, versionMajor );
        assert(VLCDialogModel::getInstance());
        qmlRegisterTypesAndRevisions<VLCDialogModel>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<DialogId>( uri, versionMajor );
        assert(DialogsProvider::getInstance());
        qmlRegisterSingletonInstance<DialogsProvider>(uri, versionMajor, versionMinor, "DialogsProvider", DialogsProvider::getInstance());
        assert(DialogErrorModel::getInstance<false>());
        qmlRegisterSingletonInstance<DialogErrorModel>(uri, versionMajor, versionMinor, "DialogErrorModel", DialogErrorModel::getInstance<false>());
        // redesign: hotkey configuration of the Keyboard Shortcuts dialog
        qmlRegisterType<HotkeysModel>( uri, versionMajor, versionMinor, "HotkeysModel" );
        // redesign (W8.3): settings side of the onboarding
        qmlRegisterType<OnboardingHelper>( uri, versionMajor, versionMinor, "OnboardingHelper" );
        // redesign: VLC's options by Settings category, plugins, pickers (Settings pages)
        qmlRegisterSingletonInstance<SettingsCatalog>( uri, versionMajor, versionMinor, "SettingsCatalog",
                                                       new SettingsCatalog( m_intf, this ) );
        // redesign (W6.5): the Add Subtitles dialog's logic; it also adds the saved subtitles
        // when a video starts, so it exists from startup
        addSubtitles = new AddSubtitles( m_intf, this );
        qmlRegisterSingletonInstance<AddSubtitles>( uri, versionMajor, versionMinor, "AddSubtitles", addSubtitles );
        qmlRegisterUncreatableType<AddSubtitlesModel>( uri, versionMajor, versionMinor, "AddSubtitlesModel", "" );
        qmlRegisterTypesAndRevisions<DialogsProvider>(uri, versionMajor);
        assert(DialogErrorModel::getInstance());
        qmlRegisterTypesAndRevisions<DialogErrorModel>(uri, versionMajor);

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    {
        const char* uri = "VLC.Menus";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.Menus
        qmlRegisterType<StringListMenu>( uri, versionMajor, versionMinor, "StringListMenu" );
        qmlRegisterType<SortMenu>( uri, versionMajor, versionMinor, "SortMenu" );
        qmlRegisterType<SortMenuVideo>( uri, versionMajor, versionMinor, "SortMenuVideo" );
        qmlRegisterType<SortMenuAlbums>( uri, versionMajor, versionMinor, "SortMenuAlbums" );
        qmlRegisterType<QmlGlobalMenu>( uri, versionMajor, versionMinor, "QmlGlobalMenu" );
        qmlRegisterType<QmlMenuBar>( uri, versionMajor, versionMinor, "QmlMenuBar" );
        // redesign: VLC's menus drawn by the QML main menu and right-click menu
        qmlRegisterType<RdMenuModel>( uri, versionMajor, versionMinor, "RdMenuModel" );
        qmlRegisterTypesAndRevisions<StringListMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<SortMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<SortMenuVideo>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<SortMenuAlbums>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<QmlGlobalMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<QmlMenuBar>( uri, versionMajor );

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    {
        const char* uri = "VLC.Player";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.Player
        qmlRegisterUncreatableType<TrackListModel>(uri, versionMajor, versionMinor, "TrackListModel", "available tracks of a media (audio/video/sub)" );
        qmlRegisterUncreatableType<TitleListModel>(uri, versionMajor, versionMinor, "TitleListModel", "available titles of a media" );
        qmlRegisterUncreatableType<ChapterListModel>(uri, versionMajor, versionMinor, "ChapterListModel", "available chapters of a media" );
        qmlRegisterUncreatableType<ProgramListModel>(uri, versionMajor, versionMinor, "ProgramListModel", "available programs of a media" );
        assert(m_intf->p_mainPlayerController);
        qmlRegisterSingletonInstance<PlayerController>(uri, versionMajor, versionMinor, "Player", m_intf->p_mainPlayerController);
        // redesign: effects and options shown in the settings sidebar, and the per-show presets
        RdEffects* effects = new RdEffects(m_intf, m_intf->p_mainPlayerController, this);
        qmlRegisterSingletonInstance<RdEffects>(uri, versionMajor, versionMinor, "RdEffects", effects);
        qmlRegisterSingletonInstance<RdPresets>(uri, versionMajor, versionMinor, "RdPresets",
                                                new RdPresets(m_intf, effects, this));
        // redesign: seek bar preview frames (P2-04)
        m_seekThumbnailer = new RdSeekThumbnailer(m_intf, m_intf->p_mainPlayerController, this);
        qmlRegisterSingletonInstance<RdSeekThumbnailer>(uri, versionMajor, versionMinor, "RdSeekThumbnailer",
                                                        m_seekThumbnailer);
        // redesign: video filter preset previews (VIDEO_INDEX row 139)
        m_filterPreview = new RdFilterPreview(m_intf, m_intf->p_mainPlayerController, this);
        qmlRegisterSingletonInstance<RdFilterPreview>(uri, versionMajor, versionMinor, "RdFilterPreview",
                                                      m_filterPreview);
        // redesign: waveform seek bar (P6-06): the playing file's waveform, and its bars
        qmlRegisterSingletonInstance<RdWaveform>(uri, versionMajor, versionMinor, "RdWaveform",
                                                 new RdWaveform(m_intf, m_intf->p_mainPlayerController, this));
        // redesign: subtitles above the control bar while it covers the picture (beta)
        qmlRegisterSingletonInstance<RdSubtitleLift>(uri, versionMajor, versionMinor, "RdSubtitleLift",
                                                     new RdSubtitleLift(m_intf->p_mainPlayerController, this));
        // redesign: the on-screen messages in SlopCone's style (redesign/OSD_INVENTORY.md "Final style")
        qmlRegisterSingletonInstance<RdOsd>(uri, versionMajor, versionMinor, "RdOsd", new RdOsd(m_intf, this));
        qmlRegisterType<RdWaveformItem>(uri, versionMajor, versionMinor, "RdWaveformItem");
        // redesign: subtitle timeline seek bar (P3-16): the selected external subtitle file's
        // cue times, and their blocks
        qmlRegisterSingletonInstance<RdSubtitleTimeline>(uri, versionMajor, versionMinor, "RdSubtitleTimeline",
                                                         new RdSubtitleTimeline(m_intf, m_intf->p_mainPlayerController, this));
        qmlRegisterType<RdSubtitleTimelineItem>(uri, versionMajor, versionMinor, "RdSubtitleTimelineItem");
        // redesign (SlopCone build): Auto-sync of the selected subtitle track (SUBTITLE_AUTO_SYNC_NOTES.md);
        // a download from OpenSubtitles is synced when its setting is on. Queued: the dialog
        // signals with the player locked
        RdSubSync* subSync = new RdSubSync(m_intf, m_intf->p_mainPlayerController, this);
        qmlRegisterSingletonInstance<RdSubSync>(uri, versionMajor, versionMinor, "RdSubSync", subSync);
        if (addSubtitles)
            connect(addSubtitles, &AddSubtitles::downloadAttached, subSync, &RdSubSync::syncDownloaded,
                    Qt::QueuedConnection);
        // redesign (W8.1b / W8.2): what the Customize Player items show about the playing
        // media, and the profiles (top bar layout, settings)
        qmlRegisterSingletonInstance<RdNowPlaying>(uri, versionMajor, versionMinor, "RdNowPlaying",
                                                   new RdNowPlaying(m_mainCtx, m_intf->p_mainPlayerController, this));
        // redesign: SlopCone's own data per show and movie, kept tidy (STORAGE_CLEANUP_NOTES.md);
        // before Up Next, so it is read before the first show is detected
        RdStorage* storage = new RdStorage(m_intf, m_intf->p_mainPlayerController, this);
        // SlopCone extra (Decision 71): autoplay of the next episode of a show folder
        RdUpNext* upNext = new RdUpNext(m_intf, m_mainCtx, effects, this);
        qmlRegisterSingletonInstance<RdUpNext>(uri, versionMajor, versionMinor, "RdUpNext", upNext);
        upNext->setStorage(storage);
        if (addSubtitles)
            addSubtitles->setStorage(storage);

        // the background queue waits while a file opens and while the user seeks (also by a
        // key: a jump of the time), so playback gets the drive and the processor first
        PlayerController* player = m_intf->p_mainPlayerController;
        auto opening = std::make_shared<bool>(false);
        // the previous file's time when the new one came: its clock may still tick a moment
        auto previousTime = std::make_shared<qint64>(-1);
        connect(player, &PlayerController::inputChanged, background, [background, player, opening, previousTime](bool hasInput) {
            *opening = hasInput;
            const VLCTime time = player->getTime();
            *previousTime = time.valid() ? time.toMilliseconds() : -1;
            if (hasInput)
                background->hold(QStringLiteral("opening a file"), 8000);
        });
        connect(player, &PlayerController::playingStateChanged, background, [background, opening](PlayerController::PlayingState state) {
            if (state == PlayerController::PLAYING_STATE_PLAYING)
            {
                *opening = false;
                background->release(QStringLiteral("opening a file"));
            }
        });
        // Next from one playing file to another: the state stays "playing", so the new file's
        // first time ends the hold (it lasted its full 8 s: STATUS #127 retest); a time past the
        // previous file's is still that file's clock
        connect(player, &PlayerController::timeChanged, background, [background, player, opening, previousTime]() {
            const qint64 time = player->getTime().toMilliseconds();
            if (*opening && player->getPlayingState() == PlayerController::PLAYING_STATE_PLAYING
                && time > 0 && (*previousTime < 0 || time < *previousTime))
            {
                *opening = false;
                background->release(QStringLiteral("opening a file"));
            }
        });
        connect(player, &PlayerController::seekRequested, background, [background]() {
            background->hold(QStringLiteral("seeking"), 1500);
        });
        // a seek by a key: the time jumps more than the playback (at its rate) moved
        auto clock = std::make_shared<QElapsedTimer>();
        auto lastTime = std::make_shared<qint64>(-1);
        connect(player, &PlayerController::timeChanged, background, [background, player, clock, lastTime]() {
            const qint64 time = player->getTime().toMilliseconds();
            const qint64 wall = clock->isValid() ? clock->restart() : (clock->start(), 0);
            const bool playing = player->getPlayingState() == PlayerController::PLAYING_STATE_PLAYING;
            const double expected = playing ? double(wall) * player->getRate() : 0.0;
            if (*lastTime >= 0 && std::fabs(double(time - *lastTime) - expected) > 2000.0)
                background->hold(QStringLiteral("seeking"), 1500);
            *lastTime = time;
        });
        // a pause, or a file opening, starts the count again (the time stood still meanwhile)
        connect(player, &PlayerController::playingStateChanged, background, [clock, lastTime]() {
            clock->invalidate();
            *lastTime = -1;
        });
        RdProfiles* profiles = new RdProfiles(m_intf, m_mainCtx, this);
        // a profile switch brings its autoplay options (UP_NEXT_PLAN.md Q5)
        connect(profiles, &RdProfiles::applied, upNext, &RdUpNext::reloadSettings);
        qmlRegisterSingletonInstance<RdProfiles>(uri, versionMajor, versionMinor, "RdProfiles", profiles);
        // redesign: the Show Statistics and Show Metadata panels of the player (W4.3b)
        qmlRegisterType<RdInputStats>(uri, versionMajor, versionMinor, "RdInputStats");
        qmlRegisterType<RdMediaMeta>(uri, versionMajor, versionMinor, "RdMediaMeta");
        qmlRegisterTypesAndRevisions<TrackListModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<TitleListModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<ChapterListModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<ProgramListModel>( uri, versionMajor );
        assert(MainPlayerController::getInstance());
        qmlRegisterTypesAndRevisions<PlayerController>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<MainPlayerController>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<TimedText>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<PlayerHighResolutionTimeUpdater>( uri, versionMajor );
        qmlRegisterNamespaceAndRevisions(&VLCTickForeign::staticMetaObject, uri, versionMajor);
        qmlRegisterTypesAndRevisions<VLCDuration>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<VLCTime>(uri, versionMajor);

        qmlRegisterTypesAndRevisions<QmlBookmarkMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<QmlProgramMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<QmlRendererMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<QmlSubtitleMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<QmlAudioMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<QmlAudioContextMenu>( uri, versionMajor );

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    {
        const char* uri = "VLC.PlayerControls";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.PlayerControls
        qmlRegisterTypesAndRevisions<ControlbarProfileModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<ControlbarProfile>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<PlayerControlbarModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<ControlListModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<ControlListFilter>( uri, versionMajor );


        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    {
        const char* uri = "VLC.Playlist";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.Playlist
        qmlRegisterTypesAndRevisions<PlaylistItem>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<PlaylistListModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<PlaylistContextMenu>( uri, versionMajor );

        assert(MainPlaylistController::getInstance());
        qmlRegisterTypesAndRevisions<PlaylistController>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<MainPlaylistController>(uri, versionMajor);

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    {
        const char* uri = "VLC.Network";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.Network
        qmlRegisterTypesAndRevisions<NetworkMediaModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<NetworkDeviceModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<NetworkSourcesModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<AddonsModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<StandardPathModel>( uri, versionMajor );

        qmlRegisterTypesAndRevisions<MLFoldersBaseModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLFoldersModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLBannedFoldersModel>( uri, versionMajor );

        qmlRegisterTypesAndRevisions<NetworkMediaContextMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<NetworkDeviceContextMenu>( uri, versionMajor );

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    {
        const char* uri = "VLC.Style";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.Style
        qmlRegisterTypesAndRevisions<ColorSchemeModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<ColorContext>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<ColorProperty>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<SystemPalette>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<VLCIcons>( uri, versionMajor );

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    {
        const char* uri = "VLC.Util";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.Util
        qmlRegisterTypesAndRevisions<QmlKeyHelper>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<Effects>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<SVGColorImageBuilder>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<SVGColorImage>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<VLCAccessImage>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<DelayEstimator>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<WheelToVLCConverter>( uri, versionMajor );

        qmlRegisterTypesAndRevisions<ImageLuminanceExtractor>( uri, versionMajor );

        qmlRegisterTypesAndRevisions<ItemKeyEventFilter>( uri, versionMajor );

        // WARNING: This type is deprecated, do not use it.
        qmlRegisterTypesAndRevisions<FlickableScrollHandler>( uri, versionMajor );

        {
            if (var_InheritBool(m_intf, "qt-use-scroll-handler")) {
                qmlRegisterTypesAndRevisions<Kirigami::WheelHandler>( uri, versionMajor );
            } else {
                qmlRegisterType<DummyFlickableScrollHandler>(uri, versionMajor, versionMinor, "FlickableScrollHandler");
            }
        }

        qmlRegisterTypesAndRevisions<ListSelectionModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<TextureProviderObserver>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<TextureProviderIndirection>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<SGManipulator>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<AccessibleCompatAttached>( uri, versionMajor );

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    {
        const char* uri = "VLC.Widgets";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.Widgets
        qmlRegisterType<CSDThemeImage>(uri, versionMajor, versionMinor, "CSDThemeImage");
        qmlRegisterType<ViewBlockingRectangle>( uri, versionMajor, versionMinor, "ViewBlockingRectangle" );
        // redesign: EQ preset curve icons (VIDEO_INDEX rows 132-134)
        qmlRegisterType<RdEqCurveItem>( uri, versionMajor, versionMinor, "RdEqCurveItem" );
        qmlRegisterTypesAndRevisions<CSDThemeImage>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<ViewBlockingRectangle>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<RoundedCornerMask>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<FadingEdgeMask>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<PointingToolTipAttached>( uri, versionMajor );
#ifdef QT_QUICK_PRIVATE
        qmlRegisterTypesAndRevisions<ShaderEffectExt>(uri, versionMajor);
#endif

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    if (m_mainCtx->hasMediaLibrary())
    {
        const char* uri = "VLC.MediaLibrary";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.MediaLibrary
        assert(MediaLib::getInstance());
        qmlRegisterTypesAndRevisions<MediaLib>(uri, versionMajor);

        qmlRegisterUncreatableType<MLItemId>( uri, versionMajor, versionMinor, "mediaId", "");
        qmlRegisterUncreatableType<MLBaseModel>( uri, versionMajor, versionMinor, "MLBaseModel", "ML Base Model is uncreatable." );
        qmlRegisterType<MLAlbumModel>( uri, versionMajor, versionMinor, "MLAlbumModel" );
        qmlRegisterType<MLArtistModel>( uri, versionMajor, versionMinor, "MLArtistModel" );
        qmlRegisterType<MLAudioModel>( uri, versionMajor, versionMinor, "MLAudioModel" );
        qmlRegisterType<MLGenreModel>( uri, versionMajor, versionMinor, "MLGenreModel" );
        qmlRegisterType<MLUrlModel>( uri, versionMajor, versionMinor, "MLUrlModel" );
        qmlRegisterType<MLMediaModel>( uri, versionMajor, versionMinor, "MLMediaModel" );
        qmlRegisterType<MLVideoModel>( uri, versionMajor, versionMinor, "MLVideoModel" );
        qmlRegisterType<MLRecentVideoModel>( uri, versionMajor, versionMinor, "MLRecentVideoModel" );
        qmlRegisterType<MLVideoGroupsModel>( uri, versionMajor, versionMinor, "MLVideoGroupsModel" );
        qmlRegisterType<MLVideoFoldersModel>( uri, versionMajor, versionMinor, "MLVideoFoldersModel" );
        qmlRegisterType<MLPlaylistListModel>( uri, versionMajor, versionMinor, "MLPlaylistListModel" );
        qmlRegisterType<MLPlaylistModel>( uri, versionMajor, versionMinor, "MLPlaylistModel" );
        qmlRegisterType<MLBookmarkModel>( uri, versionMajor, versionMinor, "MLBookmarkModel" );
        // redesign: the redesigned library (Phase 5)
        qmlRegisterUncreatableType<RdLibraryModel>( uri, versionMajor, versionMinor, "RdLibraryModel", "" );
        qmlRegisterType<RdSubfolderModel>( uri, versionMajor, versionMinor, "RdSubfolderModel" );
        qmlRegisterType<RdConcatModel>( uri, versionMajor, versionMinor, "RdConcatModel" );
        qmlRegisterType<RdCollectionModel>( uri, versionMajor, versionMinor, "RdCollectionModel" );
        qmlRegisterSingletonInstance<RdLibraryStore>( uri, versionMajor, versionMinor, "RdLibraryStore",
                                                      new RdLibraryStore(m_intf, m_mainCtx->getMediaLibrary(), this) );
        qmlRegisterTypesAndRevisions<MLItemId>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLBaseModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLAlbumModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLArtistModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLAudioModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLGenreModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLUrlModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLMediaModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLVideoModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLRecentVideoModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLVideoGroupsModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLVideoFoldersModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLPlaylistListModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLPlaylistModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLBookmarkModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLRecentMediaModel>( uri, versionMajor );

        qmlRegisterTypesAndRevisions<PlaylistListContextMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<PlaylistMediaContextMenu>( uri, versionMajor );

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    g_qmlTypesAreRegistered = true;
}

void MainUI::clearQMLTypes()
{
    qmlClearTypeRegistrations();
    g_qmlTypesAreRegistered = false;
    g_qmlTypesClearPending = false;
}

void MainUI::clearPendingQMLTypes()
{
    if (g_qmlTypesClearPending)
        clearQMLTypes();
}

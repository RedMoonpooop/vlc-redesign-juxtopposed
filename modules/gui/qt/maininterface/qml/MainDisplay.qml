/*****************************************************************************
 * Copyright (C) 2019 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * ( at your option ) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/

// redesign: the full-window library (video 10:12-10:59, 11:48-11:56, 13:48-13:55, 20:52-20:59;
// P5-06, P5-26, P5-27, P6-21): the window's top bar (cone, "...", the centered window title,
// the window buttons; 11:48 no sidebar toggle or folder chip), the library (RdLibraryView,
// shared with the compact library next to the video) and the mini player at the bottom right.
// Without the media library, VLC's own home page is shown.
import QtQuick
import QtQuick.Window

import VLC.Style
import VLC.MainInterface
import VLC.Widgets as Widgets
import VLC.Playlist
import VLC.Player

import VLC.Util
import VLC.Dialogs

FocusScope {
    id: g_mainDisplay

    Accessible.role: Accessible.Pane
    Accessible.name: qsTr("Main display")
    AccessibleCompat.id: "mainDisplay"

    property bool _showCSD: MainCtx.clientSideDecoration
        && !(MainCtx.intfMainWindow.visibility === Window.FullScreen)

    // the redesign replaced upstream's LocalTopbar with the player's TopBar (id topBar); the merge
    // left the old localTopbar references, so alias it to topBar (Navigation.upItem + mainRow anchor)
    readonly property alias localTopbar: topBar

    Component.onCompleted: {
        // without a picture-in-picture video, the video cannot keep playing in the library
        if (!MainCtx.canShowVideoPIP && MainCtx.hasEmbededVideo)
            MainPlaylistController.stop()
    }

    // the library's own history (Escape, mouse back, the swipe-back gesture in MainInterface.qml);
    // VLC's home page without the media library keeps VLC's History
    readonly property bool canGoBack: library.item?.canGoBack ?? !History.previousEmpty

    function goBack() {
        if (library.item && library.item.goBack)
            library.item.goBack()
        else
            History.previous()
    }

    // Escape goes back in the library
    Navigation.cancelAction: function() {
        g_mainDisplay.goBack()
    }

    // Ctrl+F searches the library (its Search field) instead of VLC's global Ctrl+F "Open
    // Folder" (Ctrl+O and the main menu still open files and folders); the shortcut override
    // comes before the global shortcut
    Keys.onShortcutOverride: (event) => {
        if (KeyHelper.matchSearch(event) && library.item && library.item.focusSearch) {
            event.accepted = true
            library.item.focusSearch()
        } else if (event.key === Qt.Key_L && event.modifiers === Qt.ControlModifier && miniPlayer.visible) {
            // Ctrl+L (VLC's play queue toggle) shows and hides the mini player's queue, the
            // library's play queue (Decision 3), instead of VLC's docked play queue, which
            // would then show up in the player
            event.accepted = true
            miniPlayer.queueOpen = !miniPlayer.queueOpen
        }
    }

    Keys.onPressed: (event) => {
        if (KeyHelper.matchSearch(event) && library.item && library.item.focusSearch) {
            library.item.focusSearch()
            event.accepted = true
        }
        //unhandled keys are forwarded as hotkeys
        if (!event.accepted)
            MainCtx.sendHotkey(event.key, event.modifiers)
    }

    // pinch to change the interface scale (VLC's)
    PinchHandler {
        id: interfaceScalePinchHandler

        acceptedDevices: PointerDevice.TouchScreen | PointerDevice.TouchPad

        minimumPointCount: 2
        maximumPointCount: 2

        target: null

        // Default in QPlatformTheme::defaultThemeHint is 10
        dragThreshold: ((Application.styleHints?.startDragDistance ?? 10) * 4)

        property double accumulatedDelta: 0.0

        function adjustScaleFactor() {
            // We don't want too fine change, since changing it requires reloading
            // all images from disk:
            if (accumulatedDelta >= 0.5) {
                MainCtx.setIntfUserScaleFactor(+((MainCtx.getIntfUserScaleFactor() * accumulatedDelta).toFixed(2)))
                accumulatedDelta = 0.0
            }
        }

        scaleAxis.onActiveValueChanged: (delta) => {
            if (delta < 0.25)
                return

            accumulatedDelta += delta

            // Naive compression:
            Qt.callLater(interfaceScalePinchHandler.adjustScaleFactor)
        }

        onActiveChanged: {
            if (!active) {
                accumulatedDelta = 0.0
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: VLCStyle.palette.rdBgB1
    }

    MenuTopbar {
        id: menuTopbar
        z: 6

        visible: MainCtx.hasToolbarMenu
        enabled: visible

        anchors {
            top: parent.top
            right: parent.right
            left: parent.left
        }
    }

    // window top bar: the player's top bar without its sidebar toggle and folder chip (Figma
    // Player-3.png, video 11:48), so both bars line up exactly; the title is the playing media's,
    // VLC's name when nothing plays
    TopBar {
        id: topBar

        z: 5
        anchors.top: menuTopbar.visible ? menuTopbar.bottom : parent.top
        anchors.left: parent.left
        anchors.right: parent.right

        topMargin: VLCStyle.applicationVerticalMargin
        sideMargin: VLCStyle.applicationHorizontalMargin
        textWidth: width

        showLibraryButtons: false
        accessibleName: qsTr("Library top bar")
        title: Player.isStarted ? (Player.title !== "" ? Player.title : Player.name)
                                : Brand.title
        showCSD: g_mainDisplay._showCSD
    }

    // the library (VLC's own home page without the media library)
    Loader {
        id: library

        anchors.top: topBar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: loaderUpdatePane.top
        anchors.leftMargin: VLCStyle.applicationHorizontalMargin
        anchors.rightMargin: VLCStyle.applicationHorizontalMargin

        focus: true
        source: MainCtx.mediaLibraryAvailable ? "qrc:///qt/qml/VLC/MediaLibrary/RdLibraryView.qml"
                                              : "qrc:///qt/qml/VLC/MainInterface/NoMedialibHome.qml"
    }

    // the mini player and its queue (W5.8), over the library at the bottom right
    RdMiniPlayer {
        id: miniPlayer

        parent: library
        z: 4
        visible: Player.isStarted
        topInset: library.item && library.item.headerHeight !== undefined ? library.item.headerHeight : 0

        onFolderClicked: {
            if (library.item && library.item.revealMrl)
                library.item.revealMrl(Player.url.toString())
        }
    }

    FocusScope {
        id: mainRow
        anchors {
            top: localTopbar.bottom
            right: parent.right
            left: parent.left
            bottom: parent.bottom
        }
        z: 0
        Navigation.parentItem: g_mainDisplay
        Rectangle {
            id: stackViewParent
            // This rectangle is used to display the effect in
            // the area of miniplayer background.
            // We can not directly apply the effect on the
            // view because its size is limited and the effect
            // should exceed the size. Also, it is beneficial
            // to have a rectangle here because if the background
            // is transparent we would lose subpixel font rendering
            // support.
            z: 1
            anchors.fill: parent
            implicitWidth: stackView.implicitWidth
            implicitHeight: stackView.implicitHeight
            color: theme.bg.primary
            layer.enabled: MainCtx.backdropBlurRequested() &&
                           (GraphicsInfo.shaderType === GraphicsInfo.RhiShader) &&
                           (miniPlayer.visible ||
                            !!loaderUpdatePane.item?.visible ||
                            sidebar.needExternalBackgroundProvider ||
                            playlistLoader.needExternalBackgroundProvider)
            // Blurring requires to access neighbour pixels, thus the source texture should be bigger than
            // the effect so that the effect have access to the neighbor pixels for the pixels near the
            // border, where the extra size would depend on the blur configuration. When the source is
            // static, this problem is harder to notice, but when the source is not static, such as
            // during scrolling, not considering this causes glitches in the bottom side. `PartialEffect`,
            // since 03b0de26, already provides the effect the whole source texture with a proper sub-rect,
            // so the effect here can sample the top edge neighbour pixels, but for the bottom edge we
            // need to configure the layer:
            readonly property int edgeExtension: 16
            // The layer width is smaller than the item width, this is intentional because we do not want
            // to include the area that playqueue occupies in the layer since it is empty. Note that we
            // still want to do layering here, because even though the layer is smaller than the item
            // size, what we display is covered by the item size. The effect, which needs to cover the
            // item width is going to respect the empty area due to clamp to edge behavior, so we don't
            // need to use background coloring. It is currently a todo to further reduce video memory
            // consumption by covering the effect for only the area of interest, currently the blur
            // effect does not support having an extension area for postprocessing.
            layer.sourceRect: Qt.rect(stackView.x - edgeExtension,
                                      0,
                                      Helpers.alignUp(stackView.width + (2 * edgeExtension), alignNumber),
                                      Helpers.alignUp(height + edgeExtension, alignNumber))
            property real eDPR: MainCtx.effectiveDevicePixelRatio(Window.window) || 1.0
            readonly property int alignNumber: Helpers.denominatorForFloat(eDPR)
            Connections {
                target: MainCtx
                function onIntfDevicePixelRatioChanged() {
                    stackViewParent.eDPR = MainCtx.effectiveDevicePixelRatio(stackViewParent.Window.window) || 1.0
                }
            }
            Rectangle {
                // Extension of parent rectangle for edge and fractional scale alignment extension.
                anchors.fill: parent
                anchors.margins: -(stackViewParent.edgeExtension + fractionalScaleExtensionSize)
                // With fractional scale, if we align up the layer size to make sure the size is
                // an integer, we also need to extend here because the background must cover the
                // extension area. 8 should be enough for the fractions that we care (.25, .5, .75).
                // Note that the background extension here does not consume additional video memory.
                readonly property real fractionalScaleExtensionSize: (stackViewParent.alignNumber > 1 ? 8.0 : 0.0)
                visible: stackViewParent.layer.enabled && (height > 0 && width > 0)
                // We can't simply adjust the color because the color might not be opaque,
                // so we use border instead. Note that border is always placed inside the
                // rectangle:
                border.width: -anchors.margins
                border.color: parent.color
                color: "transparent"
            }
            layer.effect: Widgets.PartialEffect {
                id: stackViewParentLayerEffect
                // Setting `height` does not seem to work here. Anchoring the effect is not very nice, but it works:
                anchors.fill: stackViewParent // WARNING: layered item is not necessarily the visual parent of its layer effect.
                anchors.bottomMargin: (stackViewParent.height - stackViewParent.layer.sourceRect.height)
                // Layer width is limited to `stackView` width to save memory, in `PartialEffect` the source visual uses the
                // size of the `PartialEffect` unless `sourceVisualRect` is used, so we define the boundary in `PartialEffect`
                // for the source visual here. The effect rect exceeds the boundaries of `PartialEffect` due to this (see
                // `effectRect`), which is not particularly nice, but there is not much we can do about that here without
                // using `sourceVisualRect`, and saving video memory is considered more important:
                anchors.rightMargin: (stackViewParent.width - stackViewParent.layer.sourceRect.width - stackViewParent.layer.sourceRect.x)
                anchors.leftMargin: stackViewParent.layer.sourceRect.x
                blending: stackViewParent.color.a < (1.0 - Number.EPSILON)
                effectRects: {
                    let ret = []
                    if (miniPlayer.visible || loaderUpdatePane.item?.visible)
                        ret.push(bottomEffectRect)
                    if (sidebar.needExternalBackgroundProvider)
                        ret.push(leftEffectRect)
                    if (playlistLoader.needExternalBackgroundProvider)
                        ret.push(rightEffectRect)
                    return ret
                }
                // For mini player and update pane:
                // Each pass of the blur effect also suffers from the border neighbour pixel issue mentioned
                // above, making all the borders problematic, to a less considerable extent. For that reason,
                // we extend both the top and the bottom edges and use viewport to prevent overdraw:
                readonly property rect bottomEffectRect: Qt.rect(-stackView.x,
                                                                 stackView.height - stackViewParent.edgeExtension,
                                                                 stackViewParent.width + 2 * stackViewParent.edgeExtension,
                                                                 loaderUpdatePane.height + miniPlayer.height + 2 * stackViewParent.edgeExtension)
                // For side navigation pane when screen is small:
                // We don't care edge extension here, since it becomes obvious only when the main view is scrolled (relevant with mini player).
                readonly property rect leftEffectRect: Qt.rect(stackViewParent.edgeExtension,
                                                               0.0,
                                                               sidebar.width,
                                                               sidebar.height)
                // For side playlist pane when screen is small:
                // We don't care edge extension here, since it becomes obvious only when the main view is scrolled (relevant with mini player).
                readonly property rect rightEffectRect: Qt.rect(stackViewParent.edgeExtension +
                                                                (sidebar.needExternalBackgroundProvider ? playlistLoader.x
                                                                                                        : (playlistLoader.x - sidebar.width)),
                                                                0.0,
                                                                playlistLoader.width,
                                                                playlistLoader.height)
                // WARNING: We are not using `sourceVisualRect` because it is not trivial to guarantee that
                //          the visual (`ShaderEffect`) scene graph sizing and sub-texturing are synchronized.
                //          This can cause the visual to deviate from 1:1 representation of the texture
                //          momentarily, leading to sizing glitches during initialization and animations.
                // NOTE: This is a `Component`, the effect item is instantiated by `PartialEffect`:
                effect: Widgets.FrostedGlassEffect {
                    id: frostedGlassEffect
                    ColorContext {
                        id: frostedTheme
                        palette: VLCStyle.palette
                        colorSet: ColorContext.Window
                    }
                    backgroundColor: (ready ? "transparent" : stackViewParent.color)
                    tint: frostedTheme.bg.secondary
                    // We only care about edge extension in mini player (by checking if `index` is 0),
                    // since it becomes obvious only when the main view is scrolled:
                    required property int index
                    readonly property bool forBottomArea: (miniPlayer.visible || !!loaderUpdatePane.item?.visible) && (index === 0)
                    // Prevent overdraw (the extension margin should not be painted).
                    // This also saves video memory compared to solely using visual rect.
                    // Note that viewport rect does not cover edge extension in y-axis
                    // but covers edge extension in x-axis because we don't want to
                    // have artifacts with regard to clamp-to-edge texture extension
                    // in x-axis (relevant with delegate background coloring in list
                    // view mode). Since we don't do texture extension in y-axis, we
                    // don't need to cover the edge extension in y-axis, which allows
                    // us to save some video memory (as opposed to `visualRect`).
                    viewportRect: forBottomArea ? Qt.rect(stackView.x,
                                                          stackViewParent.edgeExtension,
                                                          stackView.width + (2 * stackViewParent.edgeExtension),
                                                          height - (2 * stackViewParent.edgeExtension))
                                                : Qt.rect(0.0, 0.0, 0.0, 0.0)
                    visualRect: forBottomArea ? Qt.rect(stackViewParent.edgeExtension,
                                                        viewportRect.y,
                                                        width - (2 * stackViewParent.edgeExtension),
                                                        viewportRect.height)
                                              : Qt.rect(0, 0, 0, 0)
                }
            }
            Widgets.PageLoader {
                id: stackView
                focus: true
                anchors.fill: parent
                anchors.leftMargin: (sidebar.visible && (VLCStyle.isScreenSmall ? (sidebar.state === "") : true)) ? sidebar.width : 0.0
                anchors.rightMargin: (playlistLoader.shown && !VLCStyle.isScreenSmall)
                                     ? playlistLoader.width
                                     : 0
                anchors.bottomMargin: g_mainDisplay.displayMargin
                // Prevent animating x on collapse with overlayed side navigation bar:
                Binding on anchors.leftMargin {
                    when: (VLCStyle.isScreenSmall && sidebar.state === "" && sidebarTransition.running)
                    value: 0.0
                }
                pageModel: g_mainDisplay.pageModel
                leftPadding: sidebar.visible  ? 0 : VLCStyle.applicationHorizontalMargin
                rightPadding: playlistLoader.shown ? 0 : VLCStyle.applicationHorizontalMargin
                // Top-left corner rounding:
                // `RoundedCornerMask` replaces the area outside of the arc with anti-aliasing,
                // regardless of the page content, but it requires RHI. Otherwise, we don't draw the rounded corner
                Widgets.RoundedCornerMask {
                    id: topLeftCornerBackground
                    anchors.left: stackView.left
                    anchors.leftMargin: 0
                    anchors.top: stackView.top
                    z: 99
                    width: VLCStyle.mainView_topLeftRadius
                    height: VLCStyle.mainView_topLeftRadius
                    visible: supported && sidebar.visible
                    color: sidebar.background.color
                }
                onCurrentItemChanged: {
                    if (currentItem) {
                        {
                            // Main pages need to compensate for the mini player:
                            if (currentItem.displayMarginEnd !== undefined)
                                currentItem.displayMarginEnd = Qt.binding(() => { return g_mainDisplay.displayMargin })
                            if (currentItem.enableEndFade !== undefined)
                                currentItem.enableEndFade = Qt.binding(() => { return (g_mainDisplay.hasMiniPlayer === false) })
                        }
                    }
                }
                Navigation.parentItem: g_mainDisplay
                Navigation.upItem: localTopbar
                Navigation.rightItem: playlistLoader
                Navigation.leftItem: sidebar
                Navigation.downItem: loaderUpdatePane
            }
        }
        MouseArea {
            id: smallScreenOverlay
            // overlay for smallscreens
            z: 2
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: parent.height - g_mainDisplay.displayMargin
            visible: VLCStyle.isScreenSmall && (playlistLoader.shown || (sidebar.visible && (sidebar.state === "expanded")))
            hoverEnabled: true
            onClicked:  pannelVisiblity.hideVisiblePanels()
            // Capture WheelEvents before they reach stackView
            onWheel: (wheel) => {
                wheel.accepted = true
            }
            Rectangle {
                anchors.fill: parent
                anchors.leftMargin: sidebar.visible ? sidebar.width : 0.0
                anchors.rightMargin: playlistLoader.shown ? playlistLoader.width : 0.0
                color: "black"
                opacity: 0.4
            }
        }
        SideNavigationPane {
            id: sidebar
            z: 3
            anchors {
                top : parent.top
                left: parent.left
            }
            width: VLCStyle.isScreenReallySmall ? 0.0 : collapsedWidth
            property real collapsedWidth: VLCStyle.icon_normal + VLCStyle.margin_small + VLCStyle.margin_xsmall + VLCStyle.applicationHorizontalMargin
            delegateShowText: (state === "expanded")
            visible: (width > 0.0)
            height: parent.height - g_mainDisplay.displayMargin
            property int maximumWidth: Math.max(minimumWidth, (g_mainDisplay.width + sidebarResizeHandle.width) / 3)
            topPadding: 0
            leftPadding: 0
            rightPadding: sidebarResizeHandle.visible ? sidebarResizeHandle.visualBorder.width : 0.0
            bottomPadding: VLCStyle.applicationVerticalMargin + VLCStyle.margin_small
            safeAreaLeftMargin: VLCStyle.applicationHorizontalMargin
            useAcrylic: (VLCStyle.isScreenSmall ? (sidebar.state === "" && !sidebarTransition.running) : true) // See `694d51a7` for the reasoning.
            // Otherwise `stackViewParent`'s layer effect becomes the background provider
            background.visible: useAcrylic || (!MainCtx.backdropBlurRequested() || (GraphicsInfo.shaderType !== GraphicsInfo.RhiShader))
            readonly property bool needExternalBackgroundProvider: (visible && !background?.visible)
            view.fadingEdge.uniformBackdrop: useAcrylic
            NavigationBarContextMenu {
                id: navigationBarContextMenu
                ctx: MainCtx
                model: sidebar.model
                onPageRequested: (uri) => {
                    if (stackView.isDefaulLoadedForPath([...uri]) ||
                        History.exactMatch(History.viewPath, uri)) {
                        stackView.positionContentAtBeginning()
                        return
                    }
                    History.push(uri)
                }
            }
            onItemClicked: (modelUri, item) => {
                console.assert(modelUri)
                console.assert(item)
                if ((sidebar.state !== 'expanded') && item.expandable) {
                    // TODO: Investigate opening the menu on hover, if
                    //       we switch to `Popup.Item` type of menus.
                    const mappedPos = item.mapToGlobal(item.width, 0)
                    navigationBarContextMenu.popup(item.index, mappedPos, !item.hovered)
                    return
                }
                if (stackView.isDefaulLoadedForPath([...modelUri]) ||
                    !!modelUri.length && History.exactMatch(History.viewPath, modelUri)) {
                    stackView.positionContentAtBeginning()
                    return
                }
                History.push(modelUri)
            }
            implicitWidth: Math.round(Helpers.clamp(MainCtx.navigationPanel.width, minimumWidth, maximumWidth))
            Navigation.parentItem: g_mainDisplay
            Navigation.upItem: localTopbar
            Navigation.downItem: loaderUpdatePane
            Navigation.rightItem: stackView.currentItem
            state: pannelVisiblity.showNavigation ? "expanded" : ""
            onVisibleChanged: {
                if (!visible) {
                    stackView.focus = true
                }
            }
            Component.onCompleted: {
                Qt.callLater(() => { sidebarTransition.enabled = true; })
            }
            states: State {
                name: "expanded"
                PropertyChanges {
                    sidebar.width: sidebar.implicitWidth
                }
            }
            transitions: Transition {
                id: sidebarTransition
                enabled: false
                from: ""; to: "expanded";
                reversible: true
                NumberAnimation {
                    property: "width"
                    duration: VLCStyle.duration_short
                    easing.type: Easing.InOutSine
                }
            }
            PaneResizeHandle {
                id: sidebarResizeHandle
                parent: sidebar
                target: sidebar
                panelObject: MainCtx.navigationPanel
                atRight: true
                resizeHandle.visible: (sidebar.state === "expanded") && !VLCStyle.isScreenSmall
                visualBorder.visible: !topLeftCornerBackground.visible
                minimumWidth: sidebar.minimumWidth
                maximumWidth: sidebar.maximumWidth
                anchors {
                    top: parent.top
                    bottom: parent.bottom
                    right: parent.right
                }
            }
        }
        Loader {
            id: playlistLoader
            z: 3
            anchors {
                top: parent.top
                right: parent.right
            }
            width: 0
            visible: false
            height: parent.height - g_mainDisplay.displayMargin
            active: MainCtx.playqueuePanel.docked
            state: ((status === Loader.Ready) && pannelVisiblity.showPlayqueue) ? "expanded" : ""
            readonly property bool shown: (status === Loader.Ready) && item.visible
            readonly property bool needExternalBackgroundProvider: (shown && !item?.background?.visible)
            onVisibleChanged: {
                if (!visible) {
                    stackView.focus = true
                }
            }
            Component.onCompleted: {
                Qt.callLater(() => { playlistTransition.enabled = true; })
            }
            states: State {
                name: "expanded"
                PropertyChanges {
                    playlistLoader.width: playlistLoader.implicitWidth
                    playlistLoader.visible: true
                }
            }
            transitions: Transition {
                id: playlistTransition
                enabled: false
                from: ""; to: "expanded";
                reversible: true
                SequentialAnimation {
                    PropertyAction { property: "visible" }
                    NumberAnimation {
                        property: "width"
                        duration: VLCStyle.duration_short
                        easing.type: Easing.InOutSine
                    }
                }
            }
            sourceComponent: PlaylistPane {
                id: playlist
                property int maximumWidth: Math.max(minimumWidth, (g_mainDisplay.width + playqueueResizeHandle.width)
                                                    / (pannelVisiblity.showNavigation ? 3 : 2))
                implicitWidth: Math.round(Helpers.clamp(MainCtx.playqueuePanel.width, minimumWidth, maximumWidth))
                focus: true
                leftPadding: playqueueResizeHandle.visualBorder.width
                rightPadding: VLCStyle.applicationHorizontalMargin
                bottomPadding: Math.max(VLCStyle.applicationVerticalMargin - g_mainDisplay.displayMargin, 0)
                topPadding: VLCStyle.layoutTitle_top_padding
                useAcrylic: !VLCStyle.isScreenSmall
                view.fadingEdge.pixelAlignedForDPR: !miniPlayer.visible
                view.fadingEdge.uniformBackdrop: useAcrylic
                // Otherwise `stackViewParent`'s layer effect becomes the background provider
                background.visible: useAcrylic || (!MainCtx.backdropBlurRequested() || (GraphicsInfo.shaderType !== GraphicsInfo.RhiShader))
                Navigation.parentItem: g_mainDisplay
                Navigation.upItem: localTopbar
                Navigation.downItem: loaderUpdatePane
                Navigation.leftItem: stackView.currentItem
                Navigation.cancelAction: function() {
                    MainCtx.playqueuePanel.visible = false
                    stackView.forceActiveFocus()
                }
                PaneResizeHandle {
                    id: playqueueResizeHandle
                    parent: playlist
                    target: playlist
                    minimumWidth: playlist.minimumWidth
                    maximumWidth: playlist.maximumWidth
                    panelObject: MainCtx.playqueuePanel
                    atRight: false
                    anchors {
                        top: parent.top
                        bottom: parent.bottom
                        left: parent.left
                    }
                }
            }
        }
    }

    // the last rows scroll out from under the mini player in a bottom corner
    Binding {
        target: library.item
        property: "bottomInset"
        when: !!library.item && library.item.bottomInset !== undefined
        value: miniPlayer.visible && !miniPlayer.atTop ? miniPlayer.height + miniPlayer.margin : 0
    }

    // track the visibility state of the side panels (upstream's pannelVisiblity object; the union
    // merge dropped the definition while keeping the references above, so they were ReferenceErrors)
    Item {
        id: pannelVisiblity
        property bool showNavigation: false
        property bool showPlayqueue: false

        Component.onCompleted: {
            onIsScreenSmallChanged()
        }

        onShowNavigationChanged: {
            if (VLCStyle.isScreenSmall && pannelVisiblity.showPlayqueue && MainCtx.playqueuePanel.docked && pannelVisiblity.showNavigation) {
                pannelVisiblity.showPlayqueue = false
            }
        }

        onShowPlayqueueChanged: {
            if (VLCStyle.isScreenSmall && pannelVisiblity.showPlayqueue && MainCtx.playqueuePanel.docked && pannelVisiblity.showNavigation) {
                pannelVisiblity.showNavigation = false
            }
        }

        function hideVisiblePanels() {
            pannelVisiblity.showNavigation = false
            MainCtx.navigationPanel.visible = false
            if (MainCtx.playqueuePanel.docked) {
                pannelVisiblity.showPlayqueue = false
                MainCtx.playqueuePanel.visible = false
            }
        }

        function toggleNavigationVisibility() {
            showNavigation = !showNavigation
            MainCtx.navigationPanel.visible = showNavigation
        }

        function togglePlayqueueVisibility() {
            showPlayqueue = !showPlayqueue
            MainCtx.playqueuePanel.visible = showPlayqueue
        }

        function onIsScreenSmallChanged() {
            //when screen becomes small hide side panels
            if (VLCStyle.isScreenSmall) {
                pannelVisiblity.showNavigation = false
                pannelVisiblity.showPlayqueue = MainCtx.playqueuePanel.visible
            } else {
                //reshow the navigation panels to original state
                pannelVisiblity.showNavigation = MainCtx.navigationPanel.visible
                pannelVisiblity.showPlayqueue =  MainCtx.playqueuePanel.visible
            }
        }

        Connections {
            target: VLCStyle

            function onIsScreenSmallChanged() {
                pannelVisiblity.onIsScreenSmallChanged()
            }
        }

        Connections {
            target: MainCtx.playqueuePanel

            function onVisibleChanged() {
                pannelVisiblity.showPlayqueue = MainCtx.playqueuePanel.visible
            }
        }

        Connections {
            target: MainCtx.navigationPanel

            function onVisibleChanged() {
                pannelVisiblity.showNavigation = MainCtx.navigationPanel.visible
            }
        }
    }

    Loader {
        id: loaderUpdatePane

        z: 2

        // WARNING: Object name is used from C++ side to acknowledge the modern update pane is loaded,
        //          if C++ side does not get this acknowledgement, the old update dialog is shown as
        //          fallback.
        objectName: "updatePaneLoader"

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        readonly property bool updateModelIsAvailable: (typeof UpdateModel !== 'undefined')

        active: updateModelIsAvailable && (shouldShow || height > 0.0)

        property int _updateStatusOnDismissal: -1
        focus: !!item

        readonly property bool shouldShow: {
            if (!updateModelIsAvailable)
                return false

            if (DialogsProvider.updateDialogVisible)
                return false

            if (UpdateModel.explicitCheck) {
                return (UpdateModel.updateStatus !== UpdateModel.Unchecked)
            } else {
                if (sidebar.loaderUpdateButton.active && !sidebar.loaderUpdateButton.suppressed)
                    return false

                if (UpdateModel.updateStatus === UpdateModel.updateStatusOnAcknowledgment)
                    return false // already dismissed with the same status

                switch (UpdateModel.updateStatus) {
                    case UpdateModel.Unchecked:
                    case UpdateModel.Checking:
                    case UpdateModel.UpToDate:
                        return false
                    default:
                        return true
                }
            }
        }

        function dismiss() {
            if (updateModelIsAvailable)
                _updateStatusOnDismissal = UpdateModel.updateStatus
            // This could be also be an assertion:
            if (updateModelIsAvailable) {
                UpdateModel.updateStatusOnAcknowledgment = UpdateModel.updateStatus
                UpdateModel.explicitCheck = undefined // Resets the property
            }

            height = 0.0
        }

        onShouldShowChanged: {
            if (shouldShow)
                height = Qt.binding(() => { return implicitHeight })
        }

        onActiveChanged: {
            if (updateModelIsAvailable && !active) {
                UpdateModel.explicitCheck = undefined // Resets the property
            }
        }

        height: 0
        clip: (height < implicitHeight)

        Behavior on height {
            NumberAnimation {
                easing.type: Easing.InOutSine
                duration: VLCStyle.duration_long
            }
        }

        source: "qrc:///qt/qml/VLC/MainInterface/UpdatePane.qml"

        onLoaded: {
            item.leftPadding = Qt.binding(function() { return VLCStyle.margin_large + VLCStyle.applicationHorizontalMargin })
            item.rightPadding = Qt.binding(function() { return VLCStyle.margin_large + VLCStyle.applicationHorizontalMargin })
            item.bottomPadding = Qt.binding(function() { return VLCStyle.margin_small + VLCStyle.applicationVerticalMargin })

            item.dismissRequested.connect(loaderUpdatePane, loaderUpdatePane.dismiss)
        }
    }

    Dialogs {
        z: 10
        bgContent: g_mainDisplay

        anchors {
            bottom: parent.bottom
            left: parent.left
            right: parent.right
        }
    }

    Widgets.FloatingNotification {
        id: notif
        z: 11

        anchors {
            bottom: parent.bottom
            left: parent.left
            right: parent.right
            margins: VLCStyle.margin_large
        }
    }

    // a video that starts opens the player (VLC's behavior)
    Connections {
        target: Player
        function onHasVideoOutputChanged() {
            if (Player.hasVideoOutput && MainCtx.hasEmbededVideo)
                MainCtx.playerView = true
        }
    }

    MouseArea {
        /// handles mouse navigation buttons
        z: 9
        anchors.fill: parent
        acceptedButtons: Qt.BackButton | Qt.ForwardButton
        cursorShape: undefined
        onClicked: (mouse) => {
            if (!library.item)
                return
            if (mouse.button === Qt.BackButton && library.item.goBack)
                library.item.goBack()
            else if (mouse.button === Qt.ForwardButton && library.item.goForward)
                library.item.goForward()
        }
    }

    // the sidebar / playlist resize handle (upstream's inline component; the union merge dropped
    // the definition while keeping the two usages above, so MainDisplay failed to load)
    component PaneResizeHandle: Item {
        id: paneResizeHandle
        required property Item target
        required property QtObject panelObject
        property alias atRight: resizeHandle.atRight

        property alias visualBorder: visualBorder
        property alias resizeHandle: resizeHandle

        property alias minimumWidth: resizeHandle.minimumWidth
        property alias maximumWidth: resizeHandle.maximumWidth

        implicitWidth: resizeHandle.width

        Rectangle {
            id: visualBorder

            anchors {
                top: parent.top
                bottom: parent.bottom
                left: resizeHandle.atRight ? undefined : parent.left
                right: resizeHandle.atRight ? parent.right: undefined
            }

            width: VLCStyle.border
            color: theme.separator
        }

        Widgets.HorizontalResizeHandle {
            id: resizeHandle

            property bool _inhibitMainInterfaceUpdate: false

            anchors {
                top: parent.top
                bottom: parent.bottom
                left: resizeHandle.atRight ? undefined : parent.left
                right: resizeHandle.atRight ? parent.right: undefined
            }

            atRight: false
            currentWidth: target.width

            visible: !VLCStyle.isScreenSmall

            onRequestedWidthChanged: {
                if (!_inhibitMainInterfaceUpdate)
                    paneResizeHandle.panelObject.width = requestedWidth
            }

            Component.onCompleted:  _updateFromMainInterface()

            function _updateFromMainInterface() {
                if (requestedWidth === paneResizeHandle.panelObject.width)
                    return

                _inhibitMainInterfaceUpdate = true
                requestedWidth = paneResizeHandle.panelObject.width
                _inhibitMainInterfaceUpdate = false
            }

            Connections {
                target: paneResizeHandle.panelObject

                function onWidthChanged() {
                    resizeHandle._updateFromMainInterface()
                }
            }
        }
    }
}

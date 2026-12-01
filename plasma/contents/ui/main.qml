import QtQuick
import QtQuick.Effects
import org.kde.plasma.plasmoid

WallpaperItem {
    id: root
    readonly property int iconStyles: ((configuration?.["IconStyles"] ?? 13) & 511) || 13
    readonly property var glyphSets: ["☠", "", "", "", "XO", "⚑⚐", "ｱｲｳｴｵｶｷｸｹｺｻｼｽｾｿﾀ01234567", "☺", ""]
    readonly property var vectorMasks: ["", "skull-only.svg", "anarchy.svg", "lightning-flat.svg", "", "", "", "", "smiley.svg", "pirate-smiley.svg"]
    readonly property var enabledIcons: glyphSets.map((glyph, index) => index)
        .filter(index => (iconStyles & (1 << index)) !== 0)

    property var prideFlagOrder: []
    property int prideFlagPosition: 30

    function nextPrideFlag() {
        if (prideFlagPosition >= 30) {
            const order = Array.from({length: 30}, (_, index) => index)
            for (let i = order.length - 1; i > 0; --i) {
                const j = Math.floor(Math.random() * (i + 1))
                const value = order[i]
                order[i] = order[j]
                order[j] = value
            }
            prideFlagOrder = order
            prideFlagPosition = 0
        }
        return prideFlagOrder[prideFlagPosition++]
    }

    function symbolFor(style, seed, age) {
        const symbols = glyphSets[style]
        if (!symbols.length)
            return ""
        let position = seed
        if (style === 6)
            position += Math.floor(Math.max(0, age) * 10) * ((seed & 1) ? 5 : 7)
        return symbols[position % symbols.length]
    }

    function prideSource(style, flagMode, flagIndex) {
        const suffix = flagMode ? flagIndex.toString().padStart(2, "0") : ""
        if (style === 0)
            return flagMode ? "pride-flags/skull-" + suffix + ".svg" : "pride-skull.svg"
        if (style === 7)
            return flagMode ? "pride-flags/smiley-" + suffix + ".svg" : "pride-smiley.svg"
        if (style === 8)
            return flagMode ? "pride-flags/pirate-smiley-" + suffix + ".svg" : "pride-pirate-smiley.svg"
        return flagMode ? "pride-flags/glyphs-" + suffix + ".png" : "pride-glyphs.png"
    }

    function prideTile(style, symbol) {
        const starts = [0, 1, 2, 3, 4, 6, 8]
        const glyph = starts[style] + Math.max(0, glyphSets[style].indexOf(symbol))
        return Qt.rect((glyph % 8) * 200, Math.floor(glyph / 8) * 200, 200, 200)
    }

    readonly property int iconCount: Math.max(1, Math.min(150, (configuration?.["IconCount"] || configuration?.["SkullCount"] || 60)))
    readonly property int speedPixels: {
        const speed = configuration?.["SpeedPixelsPerSecond"] ?? 0
        const legacy = configuration?.["SpeedPercent"] ?? 0
        return Math.max(1, Math.min(3000, speed || (legacy > 0 ? Math.round(legacy * 1.5) : 450)))
    }
    readonly property bool randomizeSpeed: configuration?.["RandomizeSpeed"] ?? true
    readonly property int minimumSpeed: clampSpeed(configuration?.["MinimumSpeedPixelsPerSecond"] ?? 20)
    readonly property int maximumSpeed: clampSpeed(configuration?.["MaximumSpeedPixelsPerSecond"] ?? 500)

    function clampSpeed(value) {
        return Math.max(1, Math.min(3000, value))
    }

    function iconSpeed() {
        if (!randomizeSpeed)
            return speedPixels
        const lower = Math.min(minimumSpeed, maximumSpeed)
        const upper = Math.max(minimumSpeed, maximumSpeed)
        return lower + Math.floor(Math.random() * (upper - lower + 1))
    }

    readonly property int sizePercent: clampSize(configuration?.["SizePercent"] ?? 100)
    readonly property bool randomizeSize: configuration?.["RandomizeSize"] ?? true
    readonly property int minimumSize: clampSize(configuration?.["MinimumSizePercent"] ?? 10)
    readonly property int maximumSize: clampSize(configuration?.["MaximumSizePercent"] ?? 200)

    function clampSize(value) {
        return Math.max(10, Math.min(300, value))
    }

    function iconSize() {
        if (!randomizeSize)
            return sizePercent
        const lower = Math.min(minimumSize, maximumSize)
        const upper = Math.max(minimumSize, maximumSize)
        return lower + Math.floor(Math.random() * (upper - lower + 1))
    }

    readonly property int colorMode: {
        const mode = configuration?.["ColorMode"] ?? -1
        const legacy = configuration?.["Multicolor"] ?? ""
        return mode < 0 ? (legacy === "" ? 2 : (legacy === "false" || legacy === "0" ? 1 : 0)) : mode
    }
    function cycleColor(seed, stop) {
        let value = (seed + Math.imul(stop, 0x9e3779b9)) >>> 0
        value = Math.imul(value ^ (value >>> 16), 0x45d9f3b)
        value = Math.imul(value ^ (value >>> 16), 0x45d9f3b)
        value ^= value >>> 16
        return Qt.rgba(((value >>> 16) & 255) / 255, ((value >>> 8) & 255) / 255, (value & 255) / 255, 1)
    }

    readonly property color selectedColor: configuration?.["IconColor"] || configuration?.["SkullColor"] || "#ff5b70"
    readonly property var iconColors: [
        "#ff5b70", "#ff9c43", "#ffe060", "#9bff68", "#48f5be",
        "#50d6ff", "#6d8fff", "#bc7bff", "#ff71da"
    ]
    readonly property var tintedVectorNames: ["", "skull", "anarchy", "lightning", "", "", "", "", "", ""]

    function tintedVectorPath(style, colorIndex) {
        const name = tintedVectorNames[style] ?? ""
        return name ? `tints/${name}-${colorIndex}.svg` : ""
    }

    readonly property int backgroundMode: configuration?.["BackgroundMode"] ?? 0
    readonly property color backgroundColor: configuration?.["BackgroundColor"] ?? "#000000"
    readonly property string backgroundImage: configuration?.["BackgroundImage"] ?? ""

    TextMetrics {
        id: iconMetrics
        text: "\u2620\uFE0E"
        font.family: "DejaVu Sans"
        font.pixelSize: 100
    }

    Rectangle {
        id: field
        anchors.fill: parent
        color: root.backgroundMode === 1 ? randomColor : root.backgroundColor
        clip: true
        property color randomColor: nextColor()

        function nextColor() {
            return Qt.rgba((8 + Math.floor(Math.random() * 57)) / 255,
                (8 + Math.floor(Math.random() * 57)) / 255,
                (8 + Math.floor(Math.random() * 57)) / 255, 1)
        }

        Behavior on color {
            enabled: root.backgroundMode === 1
            ColorAnimation { duration: 1250 }
        }

        Timer {
            interval: 4000
            running: root.backgroundMode === 1 && root.visible
            repeat: true
            triggeredOnStart: true
            onTriggered: field.randomColor = field.nextColor()
        }

        Image {
            anchors.fill: parent
            source: root.backgroundMode === 2 ? root.backgroundImage : ""
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            sourceSize.width: Math.min(4096, Math.ceil(width * Screen.devicePixelRatio))
            sourceSize.height: Math.min(4096, Math.ceil(height * Screen.devicePixelRatio))
        }
        readonly property real pixelRatio: Screen.devicePixelRatio
        readonly property real shortSide: Math.min(width, height)

        Timer {
            id: clock
            interval: 33
            repeat: true
            running: root.visible
            property double lastTick: Date.now()
            onRunningChanged: lastTick = Date.now()
            onTriggered: {
                const now = Date.now()
                const seconds = Math.max(0.001, Math.min(0.25, (now - lastTick) / 1000))
                lastTick = now
                for (let i = 0; i < icons.count; ++i) {
                    const icon = icons.itemAt(i)
                    if (icon)
                        icon.update(seconds)
                }
            }
        }

        Repeater {
            id: icons
            model: root.iconCount

            delegate: Item {
                id: icon
                property real originX
                property real originY
                property real depth
                property real age
                property int speed
                property int iconStyle
                property int glyphSeed
                property int prideFlag
                property real sizeScale: 1
                readonly property real rayX: originX * field.width
                readonly property real rayY: originY * field.height
                readonly property real rayLength: Math.max(1, Math.hypot(rayX, rayY))
                readonly property real directionX: rayX / rayLength
                readonly property real directionY: rayY / rayLength
                readonly property real depthRate: speed / field.pixelRatio / Math.max(1, 0.46 * rayLength)
                readonly property real unitGlyphSize: field.shortSide * 0.08 * sizeScale
                readonly property real headSize: Math.max(2, unitGlyphSize / Math.max(0.12, depth))
                property color randomTint
                property int randomTintIndex
                property real colorPhase
                property int colorSeed
                z: -depth + 3

                function spawn(initial) {
                    originX = (Math.random() * 2 - 1) * 1.25
                    originY = (Math.random() * 2 - 1) * 1.25
                    depth = initial ? 0.16 + Math.random() * 1.8 : 1.65 + Math.random() * 0.35
                    age = 0
                    randomTintIndex = Math.floor(Math.random() * root.iconColors.length)
                    randomTint = root.iconColors[randomTintIndex]
                    colorPhase = Math.random()
                    colorSeed = Math.floor(Math.random() * 0x100000000) | 0
                    speed = root.iconSpeed()
                    sizeScale = root.iconSize() / 100
                    iconStyle = root.enabledIcons[Math.floor(Math.random() * root.enabledIcons.length)]
                    glyphSeed = Math.floor(Math.random() * 0x10000000)
                    prideFlag = root.nextPrideFlag()
                }

                function spawnOpacity(sampleAge) {
                    const duration = Math.max(0.12, Math.min(1, 48 / speed))
                    const progress = Math.max(0, Math.min(1, sampleAge / duration))
                    return progress * progress * (3 - 2 * progress)
                }

                function tintAt(sampleAge) {
                    if (root.colorMode === 1)
                        return root.selectedColor
                    if (root.colorMode !== 2)
                        return randomTint

                    const phase = colorPhase + Math.max(0, sampleAge) / 0.8
                    const stop = Math.floor(phase)
                    const fraction = phase - stop
                    const from = root.cycleColor(colorSeed, stop)
                    const to = root.cycleColor(colorSeed, stop + 1)
                    return Qt.rgba(from.r + (to.r - from.r) * fraction,
                        from.g + (to.g - from.g) * fraction, from.b + (to.b - from.b) * fraction, 1)
                }

                function update(seconds) {
                    age += seconds
                    depth = 1 / (1 / depth + seconds * depthRate)
                    const margin = field.shortSide * Math.max(1 / 3, 0.04 * sizeScale / depth)
                    if (depth < 0.12 || Math.abs(originX * field.width * 0.46 / depth) >
                            field.width / 2 + margin ||
                            Math.abs(originY * field.height * 0.46 / depth) > field.height / 2 + margin) {
                        spawn(false)
                    }
                }

                Component.onCompleted: spawn(true)
                Item {
                        id: sample
                        readonly property real sampleDepth: icon.depth
                        readonly property real shade: Math.min(1, 0.56 + 0.28 / (0.45 + sampleDepth))
                        readonly property real glyphSize: Math.max(2, icon.unitGlyphSize / sampleDepth)
                        readonly property string vectorMask: root.vectorMasks[icon.iconStyle] ?? ""
                        readonly property string tintedVector: root.colorMode === 0 && vectorMask !== "" ?
                            root.tintedVectorPath(icon.iconStyle, icon.randomTintIndex) : ""
                        readonly property bool pride: root.colorMode === 3
                        readonly property bool prideFlags: root.colorMode === 4
                        readonly property bool prideStyle: pride || prideFlags
                        readonly property string symbol: root.symbolFor(icon.iconStyle, icon.glyphSeed, icon.age)
                        readonly property color tint: icon.tintAt(icon.age)
                        readonly property color shadedTint: Qt.rgba(tint.r * shade, tint.g * shade, tint.b * shade, 1)
                        readonly property real widthScale: prideStyle ? 1.22 : (vectorMask ? 1 : iconMetrics.boundingRect.width / 100)
                        readonly property real heightScale: prideStyle ? 1.22 : (vectorMask ? 1 : iconMetrics.boundingRect.height / 100)
                        opacity: icon.spawnOpacity(icon.age)
                        x: field.width / 2 + icon.rayX * 0.46 / sampleDepth
                        y: field.height / 2 + icon.rayY * 0.46 / sampleDepth

                        Text {
                            anchors.centerIn: parent
                            visible: !sample.prideStyle && !sample.vectorMask
                            color: sample.shadedTint
                            text: sample.symbol + "\uFE0E"
                            font.family: icon.iconStyle === 6 ? "Noto Sans CJK JP" : "DejaVu Sans"
                            font.pixelSize: sample.glyphSize
                        }

                        Image {
                            anchors.centerIn: parent
                            visible: sample.tintedVector !== ""
                            source: sample.tintedVector
                            sourceSize: Qt.size(160, 160)
                            width: sample.glyphSize
                            height: width
                            opacity: sample.shade
                        }

                        Loader {
                            anchors.centerIn: parent
                            active: !sample.prideStyle && sample.tintedVector === "" && sample.vectorMask !== ""
                            width: sample.glyphSize
                            height: width

                            sourceComponent: Item {
                                Image {
                                    id: mask
                                    anchors.fill: parent
                                    source: sample.vectorMask
                                    sourceSize: Qt.size(160, 160)
                                    visible: false
                                }
                                MultiEffect {
                                    anchors.fill: parent
                                    source: mask
                                    colorization: 1
                                    colorizationColor: sample.shadedTint
                                }
                            }
                        }

                        Image {
                            anchors.centerIn: parent
                            visible: sample.prideStyle
                            source: root.prideSource(icon.iconStyle, sample.prideFlags, icon.prideFlag)
                            sourceClipRect: icon.iconStyle === 0 || icon.iconStyle >= 7 ? Qt.rect(0, 0, 0, 0) :
                                root.prideTile(icon.iconStyle, sample.symbol)
                            width: sample.glyphSize * 1.22
                            height: width
                            opacity: sample.shade
                        }
                }
            }
        }
    }
}

import QtQuick

Item {
    id: root
    property int rowHeight: 36
    property int rulerHeight: 28
    property int topOffset: 0
    property int scrollY: 0
    property int versionTrigger: backend.waveVersion
    property int dragStartX: 0
    property bool dragging: false
    property double dragStartView: 0
    property bool movedDuringDrag: false

    clip: true

    onVersionTriggerChanged: waveCanvas.requestPaint()
    onScrollYChanged: waveCanvas.requestPaint()
    onWidthChanged: waveCanvas.requestPaint()
    onHeightChanged: waveCanvas.requestPaint()

    Canvas {
        id: waveCanvas
        anchors.fill: parent
        renderStrategy: Canvas.Cooperative

        onPaint: {
            var ctx = getContext("2d")
            var W = width
            var H = height
            ctx.reset()

            // Background
            ctx.fillStyle = backend.isLight ? "#f8fafc" : "#0e0f14"
            ctx.fillRect(0, 0, W, H)

            if (!backend.hasWave || W < 40) {
                ctx.fillStyle = backend.mutedColor
                ctx.font = "14px sans-serif"
                ctx.textAlign = "center"
                ctx.fillText("Select a .v/.sv or .vcd file and click Run Wave", W / 2, H / 2)
                return
            }

            var vStart = backend.viewStart
            var vSpan = Math.max(1.0, backend.viewSpan)
            var vEnd = vStart + vSpan
            var sigs = backend.waveSignals
            var rH = root.rulerHeight + root.topOffset
            var rowH = root.rowHeight

            function tToX(t) {
                return ((t - vStart) / vSpan) * W
            }

            // Ruler background
            ctx.fillStyle = backend.isLight ? "#e2e8f0" : "#171820"
            ctx.fillRect(0, 0, W, rH)
            ctx.strokeStyle = backend.borderColor
            ctx.lineWidth = 1
            ctx.beginPath()
            ctx.moveTo(0, rH + 0.5)
            ctx.lineTo(W, rH + 0.5)
            ctx.stroke()

            // Format timescale cleanly ("1ns" -> "ns", "1ps" -> "ps")
            var unitStr = backend.timescale.replace(/^1/, "")

            // Adaptive time grid ticks
            var targetTicks = Math.max(4, Math.floor(W / 110))
            var rawStep = vSpan / targetTicks
            var mag = Math.pow(10, Math.floor(Math.log(rawStep) / Math.LN10))
            var norm = rawStep / mag
            var niceStep = mag
            if (norm > 5) niceStep = 10 * mag
            else if (norm > 2) niceStep = 5 * mag
            else if (norm > 1) niceStep = 2 * mag
            if (niceStep < 1) niceStep = 1

            var firstTick = Math.ceil(vStart / niceStep) * niceStep
            ctx.font = "11px monospace"
            ctx.textAlign = "left"
            for (var tk = firstTick; tk <= vEnd + niceStep * 0.01; tk += niceStep) {
                var tx = Math.round(tToX(tk)) + 0.5
                ctx.strokeStyle = backend.isLight ? "rgba(15,23,42,0.08)" : "rgba(255,255,255,0.06)"
                ctx.beginPath()
                ctx.moveTo(tx, rH)
                ctx.lineTo(tx, H)
                ctx.stroke()

                ctx.strokeStyle = backend.mutedColor
                ctx.beginPath()
                ctx.moveTo(tx, rH - 6)
                ctx.lineTo(tx, rH)
                ctx.stroke()

                ctx.fillStyle = backend.mutedColor
                ctx.fillText(Math.round(tk).toString() + " " + unitStr, tx + 4, rH - 9)
            }

            // Signal rows
            var hiColor = backend.isLight ? "#15803d" : "#4ade80"
            var loColor = backend.isLight ? "#0284c7" : "#38bdf8"
            var busStroke = backend.isLight ? "#2563eb" : "#60a5fa"
            var busFill = backend.isLight ? "rgba(59,130,246,0.12)" : "rgba(37,99,235,0.18)"
            var xzColor = "#ef4444"

            for (var i = 0; i < sigs.length; ++i) {
                var sig = sigs[i]
                var yTop = rH + i * rowH - root.scrollY
                if (yTop + rowH < rH) continue
                if (yTop > H) break
                var yMid = yTop + rowH / 2
                var yHi = yTop + 7
                var yLo = yTop + rowH - 7

                // Selected row tint
                if (sig.index === backend.selectedSignal) {
                    ctx.fillStyle = backend.isLight ? "rgba(224,62,75,0.09)" : "rgba(224,62,75,0.14)"
                    ctx.fillRect(0, yTop, W, rowH)
                }

                // Subtle row divider
                ctx.strokeStyle = backend.isLight ? "rgba(15,23,42,0.06)" : "rgba(255,255,255,0.05)"
                ctx.beginPath()
                ctx.moveTo(0, yTop + rowH - 0.5)
                ctx.lineTo(W, yTop + rowH - 0.5)
                ctx.stroke()

                var segs = backend.signalSegments(sig.index, vStart, vEnd)
                if (sig.width <= 1) {
                    // 1-bit crisp digital square wave
                    ctx.lineWidth = 2
                    var prevY = -1
                    for (var s = 0; s < segs.length; ++s) {
                        var seg = segs[s]
                        var x0 = Math.max(0, tToX(seg.t0))
                        var x1 = Math.min(W, tToX(seg.t1))
                        if (x1 < x0) x1 = x0
                        if (seg.isX || seg.isZ) {
                            ctx.fillStyle = "rgba(239,68,68,0.18)"
                            ctx.fillRect(x0, yHi, Math.max(1, x1 - x0), yLo - yHi)
                            ctx.strokeStyle = xzColor
                            ctx.beginPath()
                            ctx.moveTo(x0, yMid)
                            ctx.lineTo(x1, yMid)
                            ctx.stroke()
                            prevY = yMid
                        } else {
                            var isHi = (seg.val & 1) === 1
                            var curY = isHi ? yHi : yLo
                            ctx.strokeStyle = isHi ? hiColor : loColor
                            ctx.beginPath()
                            if (prevY >= 0 && prevY !== curY) {
                                ctx.moveTo(x0, prevY)
                                ctx.lineTo(x0, curY)
                            } else {
                                ctx.moveTo(x0, curY)
                            }
                            ctx.lineTo(x1, curY)
                            ctx.stroke()
                            prevY = curY
                        }
                    }
                } else {
                    // Multi-bit bus with diamond edges & centered inline value labels
                    ctx.font = "11px monospace"
                    ctx.textAlign = "center"
                    ctx.textBaseline = "middle"
                    for (var b = 0; b < segs.length; ++b) {
                        var bs = segs[b]
                        var bx0 = Math.max(0, tToX(bs.t0))
                        var bx1 = Math.min(W, tToX(bs.t1))
                        var bw = bx1 - bx0
                        if (bw < 1) continue
                        var bev = Math.min(5, bw / 2)

                        ctx.beginPath()
                        ctx.moveTo(bx0, yMid)
                        ctx.lineTo(bx0 + bev, yHi)
                        ctx.lineTo(bx1 - bev, yHi)
                        ctx.lineTo(bx1, yMid)
                        ctx.lineTo(bx1 - bev, yLo)
                        ctx.lineTo(bx0 + bev, yLo)
                        ctx.closePath()
                        ctx.fillStyle = (bs.isX || bs.isZ) ? "rgba(239,68,68,0.2)" : busFill
                        ctx.fill()
                        ctx.lineWidth = 1.5
                        ctx.strokeStyle = (bs.isX || bs.isZ) ? xzColor : busStroke
                        ctx.stroke()

                        if (bw > 34) {
                            var lbl = bs.label
                            if (lbl.length * 7.2 < bw - 8) {
                                ctx.fillStyle = (bs.isX || bs.isZ) ? "#fecaca" : (backend.isLight ? "#1e3a8a" : "#dbeafe")
                                ctx.fillText(lbl, (bx0 + bx1) / 2, yMid + 0.5)
                            }
                        }
                    }
                    ctx.textBaseline = "alphabetic"
                }
            }

            // Marker line (amber dashed)
            if (backend.hasMarker) {
                var mx = tToX(backend.markerTime)
                if (mx >= -2 && mx <= W + 2) {
                    ctx.save()
                    ctx.strokeStyle = "#f59e0b"
                    ctx.lineWidth = 1.5
                    ctx.setLineDash([5, 4])
                    ctx.beginPath()
                    ctx.moveTo(mx, rH)
                    ctx.lineTo(mx, H)
                    ctx.stroke()
                    ctx.restore()
                    ctx.fillStyle = "#f59e0b"
                    ctx.beginPath()
                    ctx.moveTo(mx - 5, rH - 8)
                    ctx.lineTo(mx + 5, rH - 8)
                    ctx.lineTo(mx, rH)
                    ctx.closePath()
                    ctx.fill()
                }
            }

            // Cursor line (magenta/crimson solid)
            var cx = tToX(backend.cursorTime)
            if (cx >= -2 && cx <= W + 2) {
                ctx.strokeStyle = "#e879f9"
                ctx.lineWidth = 2
                ctx.beginPath()
                ctx.moveTo(cx, rH)
                ctx.lineTo(cx, H)
                ctx.stroke()
                ctx.fillStyle = "#e879f9"
                ctx.beginPath()
                ctx.moveTo(cx - 6, rH - 9)
                ctx.lineTo(cx + 6, rH - 9)
                ctx.lineTo(cx, rH)
                ctx.closePath()
                ctx.fill()
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        hoverEnabled: true
        cursorShape: root.dragging ? Qt.ClosedHandCursor : Qt.CrossCursor

        onPressed: function(mouse) {
            if (!backend.hasWave) return
            if (mouse.button === Qt.RightButton || (mouse.modifiers & Qt.ShiftModifier)) {
                var mt = backend.viewStart + (mouse.x / Math.max(1, width)) * backend.viewSpan
                backend.setMarkerAtTime(mt)
                return
            }
            root.dragStartX = mouse.x
            root.dragStartView = backend.viewStart
            root.dragging = true
            root.movedDuringDrag = false
        }

        onPositionChanged: function(mouse) {
            if (!root.dragging || !backend.hasWave) return
            var dx = mouse.x - root.dragStartX
            if (Math.abs(dx) > 4) {
                root.movedDuringDrag = true
                var dt = -(dx / Math.max(1, width)) * backend.viewSpan
                var targetFrac = dt / Math.max(1, backend.viewSpan)
                backend.panByFraction(targetFrac)
                root.dragStartX = mouse.x
            }
        }

        onReleased: function(mouse) {
            if (!root.dragging) return
            root.dragging = false
            if (!root.movedDuringDrag && mouse.button === Qt.LeftButton) {
                var t = backend.viewStart + (mouse.x / Math.max(1, width)) * backend.viewSpan
                backend.setCursorAtTime(t)
                if (mouse.y > root.rulerHeight + root.topOffset) {
                    var row = Math.floor((mouse.y + root.scrollY - (root.rulerHeight + root.topOffset)) / root.rowHeight)
                    if (row >= 0 && row < backend.waveSignals.length)
                        backend.selectedSignal = backend.waveSignals[row].index
                }
            }
        }

        onWheel: function(wheel) {
            if (!backend.hasWave) return
            var anchor = wheel.x / Math.max(1, width)
            if (wheel.angleDelta.y > 0)
                backend.zoomAt(0.75, anchor)
            else if (wheel.angleDelta.y < 0)
                backend.zoomAt(1.33, anchor)
            wheel.accepted = true
        }
    }
}

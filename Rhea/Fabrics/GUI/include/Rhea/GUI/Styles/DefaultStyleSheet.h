char DefaultWidgetsCss[] = R"css(
ScrollBar {
    scrollbar-width: 16px;
}

ScrollBarTrack {
    background-color: rgb(107 99 99);
}

ScrollBarThumb{
    background-color: rgb(198 191 191);
}

ColorPicker {
    width: 220px;
    gap: 6px;
}

ColorPickerArea {
    width: 100%;
    height: 150px;
}

ColorPickerHue {
    width: 20px;
    height: 100%;
}

ColorPickerAlpha {
    width: 100%;
    height: 16px;
}

ColorPickerAreaHandle {
    width: 10px;
    height: 10px;
    padding: 2px;
    background-color: rgb(32 32 32);
}

ColorPickerHueHandle {
    width: 100%;
    height: 6px;
    padding: 1px;
    background-color: rgb(32 32 32);
}

ColorPickerAlphaHandle {
    width: 6px;
    height: 100%;
    padding: 1px;
    background-color: rgb(32 32 32);
}

ColorPickerHandleCenter {
    width: 100%;
    height: 100%;
    background-color: rgb(245 245 245);
}

Dialog {
    padding: 8px;
}

Button {
    padding: 6px 12px;
    min-height: 24px;
}

DockArea {
    background-color: rgb(40 37 37);
    width: 100%;
    height: 100%;
}

DockSplit {
    width: 100%;
    height: 100%;
}

DockTab {
    width: 100%;
    height: 100%;
}

DockTabHeader {
    padding: 4px 8px;
    min-height: 24px;
    width: 100%;
    background-color: rgb(107 99 99);
}
DockTabHeaderTitle {
    padding-top: 2px;
    padding-left: 2px;
    width: 100%;
}
DockTabContent {
    background-color: rgb(133 133 233);
}

)css";

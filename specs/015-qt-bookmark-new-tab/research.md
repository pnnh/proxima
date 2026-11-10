# Research: 015

**Decision**: `Menu` + `acceptedButtons: Qt.RightButton` 或 `MouseArea.onClicked` 右键 `contextMenu.popup()`。  
`openBookmarkInNewTab(url)`: `const t = createTab(true); t.session.submitAddress(url); refreshTabTitleAt(activeIndex); syncActiveToUi();`

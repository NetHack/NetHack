// $NHDT-Header: NetHack 5.0 qt_set.h 2024/02/28_19:47:16 NetHack-5.0:1.5 $
// Copyright (c) Warwick Allison, 1999.
// Qt4 conversion copyright (c) Ray Chason, 2012-2014.
// NetHack may be freely redistributed.  See license for details.

// qt_set.h -- the Qt settings

#ifndef QT4SET_H
#define QT4SET_H

#define ENHANCED_PAPERDOLL /* separate size from map tiles, can be hidden */

#include "qt_bind.h" // needed for mainWidget() for updateInventory()

namespace nethack_qt_ {

class NetHackQtGlyphs;
class NetHackQtMainWindow;

class NetHackQtSettings : public QDialog {
    Q_OBJECT
public:
        int tileWidth = 16, tileHeight = 16;
#ifdef ENHANCED_PAPERDOLL
        int dollWidth = 32, dollHeight = 32;
        bool doll_is_shown = true;
#endif
        bool xcmd_by_row = false;
        int xcmd_set = 0; // all_cmds

    // dialog box for Qt-specific settings
    NetHackQtSettings();

        void updateXcmd(bool by_row, int which_set);

    NetHackQtGlyphs& glyphs();
    const QFont& normalFont();
    const QFont& normalFixedFont();
    const QFont& largeFont();
        const QFont& smallFont();

    bool ynInMessages();

signals:
    void fontChanged();
    void tilesChanged();

public slots:
    void toggleGlyphSize();
    void setGlyphSize(bool);
#ifdef ENHANCED_PAPERDOLL
    void toggleDollShown();
        void setDollShown(bool);
        void resizeDoll();
#endif

private:
    QSettings settings;

    QCheckBox whichsize;
    QSpinBox tilewidth;
    QSpinBox tileheight;
    QLabel widthlbl;
    QLabel heightlbl;
    QSize othersize;
#ifdef ENHANCED_PAPERDOLL
    QCheckBox dollshown;
    QSpinBox dollwidth;
    QSpinBox dollheight;
    QLabel dollwidthlbl;
    QLabel dollheightlbl;
#endif

    QComboBox fontsize;

        QFont normal, normalfixed, large, small;

    NetHackQtGlyphs* theglyphs;
#if 0
        void updateInventory()
        {
            static_cast <NetHackQtMainWindow *> (NetHackQtBind::mainWidget())
                ->updateInventory();
        }
#endif

private slots:
    void resizeTiles();
    void changedFont();
};

extern NetHackQtSettings* qt_settings;

} // namespace nethack_qt_

#endif

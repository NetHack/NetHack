// $NHDT-Header: NetHack 5.0 qt_click.h 2019/12/06_15:36:54 NetHack-5.0:1.1 $
// Copyright (c) Warwick Allison, 1999.
// Qt4 conversion copyright (c) Ray Chason, 2012-2014.
// NetHack may be freely redistributed.  See license for details.

// qt_click.h -- a mouse click buffer

#ifndef QT4CLICK_H
#define QT4CLICK_H

namespace nethack_qt_ {

class NetHackQtClickBuffer {
public:
    NetHackQtClickBuffer();

    bool Empty() const;
    bool Full() const;

    void Put(int x, int y, int mod);

    int NextX() const;
    int NextY() const;
    int NextMod() const;

    void Get();

private:
    enum { maxclick = 64 };
    struct ClickRec {
        int x, y, mod;
    } click[maxclick];
    int in, out;
};

} // namespace nethack_qt_

#endif

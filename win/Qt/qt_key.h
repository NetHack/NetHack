// $NHDT-Header: NetHack 5.0 qt_key.h 2021/01/08_21:47:34 NetHack-5.0:1.4 $
// Copyright (c) Warwick Allison, 1999.
// Qt4 conversion copyright (c) Ray Chason, 2012-2014.
// NetHack may be freely redistributed.  See license for details.

// qt_key.h -- a key buffer

#ifndef QT4KEY_H
#define QT4KEY_H

namespace nethack_qt_ {

// not part of any class; used in qt_menu.cpp, qt_xcmd.cpp, qt_yndlg.cpp
extern uchar keyValue(QKeyEvent *key_event);

class NetHackQtKeyBuffer {
public:
    NetHackQtKeyBuffer();

    bool Empty() const;
    bool Full() const;

    void Put(int k, int ascii, uint state);
    void Put(char a);
    void Put(const char* str);
    int GetKey();
    int GetAscii();
    Qt::KeyboardModifiers GetState();

    int TopKey() const;
    int TopAscii() const;
    Qt::KeyboardModifiers TopState() const;

        void Drain();

private:
    enum { maxkey=64 };
    int key[maxkey];
    int ascii[maxkey];
    Qt::KeyboardModifiers state[maxkey];
    int in,out;
};

} // namespace nethack_qt_

#endif

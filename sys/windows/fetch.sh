#!/bin/sh
# $NHDT-Header: NetHack 5.0 fetch.sh 2026/09/25_13:07:02 NetHack-5.0:1.5 $
# Copyright (c) Michael Allison, 2024
# NetHack may be freely redistributed.  See license for details.

if [ -f sys/windows/fetch.sh ] ; then
	export LIBDIR=lib
fi
if [ -f ../sys/windows/fetch.sh ] ; then
	export LIBDIR=../lib
fi
if [ -f ./fetch.sh ] ; then
	export LIBDIR=../../lib
fi

if [ ! -d $LIBDIR ]; then
mkdir -p $LIBDIR
fi


if [ $1 == "pdcursesmod" ]; then
 export CURLPDCSRC=https://github.com/Bill-Gray/PDCursesMod/archive/refs/tags/v4.5.4.zip
 export CURLPDCDST=pdcursesmod.zip

 if [ ! -f $LIBDIR/pdcursesmod/curses.h ] ; then
	cd $LIBDIR
	curl -L $CURLPDCSRC -o $CURLPDCDST
	/c/Windows/System32/tar -xvf $CURLPDCDST
	mkdir -p pdcursesmod
	/c/Windows/System32/tar -C pdcursesmod --strip-components=1 -xvf $CURLPDCDST
 fi
fi

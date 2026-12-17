QT += core gui widgets network
CONFIG += c++17 console
CONFIG -= app_bundle
TEMPLATE = app
TARGET = UdpChat
SOURCES += main.cpp protocol.cpp udpchat.cpp mainwindow.cpp
HEADERS += protocol.h udpchat.h mainwindow.h

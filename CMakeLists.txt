cmake_minimum_required(VERSION 3.16)

# Отдельный проект Ed25519: прямая прошивка через свой main/.
# Библиотека лежит в components/ed25519/ (её же подключают другие прошивки).
#
# Состав:
#   main/                  — приложение (app_main, демо)
#   components/ed25519/    — компонент: C++-фасад + ManufacturerSignature + TweetNaCl

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(Ed25519)

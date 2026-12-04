statecraft_library(lab1_stream SOURCES common/bit_stream.c common/bit_stream.h common/transition.h
        INCLUDES common)

statecraft_library(lab1_detector SOURCES detector/detector.c detector/detector.h
        INCLUDES detector common)
statecraft_example(lab1-detector SOURCES detector/main.c LIBS lab1_detector lab1_stream)

statecraft_library(lab1_counter SOURCES counter/counter.c counter/counter.h
        INCLUDES counter common)
statecraft_example(lab1-counter SOURCES counter/main.c LIBS lab1_counter lab1_stream)

statecraft_tests(lab1-tests SOURCES detector/detector_tests.cpp counter/counter_tests.cpp
        LIBS lab1_detector lab1_counter)

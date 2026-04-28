# See the build system documentation in IDF programming guide
# for more information about component CMakeLists.txt files.

idf_component_register(
    SRCS main.cpp         # list the source files of this component
    RF24/RF24.cpp
    RF24/utility/SPIDEV/spi.cpp
    RF24/utility/SPIDEV/gpio.cpp
    RF24/utility/SPIDEV/compatibility.cpp
    message_dispatcher.cpp
    INCLUDE_DIRS 
    .
    ./RF24 
    ./RF24/utility      # optional, add here public include directories
    PRIV_INCLUDE_DIRS   # optional, add here private include directories
    REQUIRES            # optional, list the public requirements (component names)
    PRIV_REQUIRES       # optional, list the private requirements
)

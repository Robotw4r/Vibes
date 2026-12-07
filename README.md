# Vibes, a GTK equalizer using Jack Audio Connection Kit
![a](vibes.png)

### About
An equalizer gui using fft, made with jack and gtk, orginally made for a school project.

### Installation
Assuming you're using an Ubuntu based Linux distribution. (this app may not work on a **Virtual Machine**, because **JACK server** cannot manage **sound peripherals** from a **VM**). 

##### Distro packages

A deb package is available in the [release]() section (temporarily unavailable).

##### Building from sources

Necessary libraries

```sudo apt install libgtk-3-0 libgtk-3-dev jackd2 libjack-jackd2-dev libfftw3-dev```

then, inside the repertory folder:

```cmake . && cmake --build . ``` or ```make```

##### Using Docker

Building the docker image of the app via ```docker build -t vibes .``` isn't recommended because whilst the image generates correctly and the container can be run and opens the app configuration window as intended, using JACK and peripherals in a real time context from a container isn't straightforward even though it could be done using the right ```docker run``` arguments.

In fact, we made it possible to build a docker image of the app only for the sake of learning docker and have multiple steps in our pipeline.

##### Testing

Necessary libraries

```sudo apt install lcov valgrind libglib2.0-dev libfftw3-dev jackd2 libjack-jackd2-dev libcmocka-dev```

then, inside the repertory folder:

```make test ``` or ```make run_test``` to directly run the tests and generate coverage information.

### Known issues
* Realtime mode is not working out of the box when installing the .deb package with a software installer gui 
(realtime mode prompt not showing), fix with ```dpkg-reconfigure jackd2```

* If an error occurs with JACK please follow the steps in https://jackaudio.org/faq/linux_rt_config.html.

* If a permission error occurs when using jack realtime add this line ```session required pam_limits.so``` at the end of ```/etc/pam.d/common-session``` file.

### Roadmap
* Move the CI to github workflow
* Fix the fft window
* More effects, their settings, and effect chain
* More packaging options (i.e. Flatpak for portability and security)
* App args (debug mode, change options on launch)
* Configuration saving in a .conf file
* Automatic versioning in .deb generation 

### Authors and acknowledgment

This is originally a group project realised with ziyisong59-tech and 2 other people.

### License
GPL-3.0-or-later

### Project status
The project was moved from gitlab to github.
Updates may happen, without any guarantee.
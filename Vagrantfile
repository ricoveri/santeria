Vagrant.configure("2") do |config|
  config.vm.box = "ubuntu/jammy64"
  config.vm.box_version = "20241002.0.0"

  config.vm.provider "virtualbox" do |vb|
    vb.gui = true # Enable GUI
  end

  config.vm.provision "shell", inline: <<-SHELL

    __log() {
       echo ">> $1"
    }

    # Set up custom PPAs
    # -------------------
    __log "Setting up custom PPAs"
    __log ">>>>>>>>>>>>>>>>>>>>>>"

    # Add Cmake PPA
    # Source: https://apt.kitware.com/
    test -f /usr/share/doc/kitware-archive-keyring/copyright ||
    wget -O - https://apt.kitware.com/keys/kitware-archive-latest.asc 2>/dev/null | gpg --dearmor - | sudo tee /usr/share/keyrings/kitware-archive-keyring.gpg >/dev/null
    echo 'deb [signed-by=/usr/share/keyrings/kitware-archive-keyring.gpg] https://apt.kitware.com/ubuntu/ jammy main' | sudo tee /etc/apt/sources.list.d/kitware.list >/dev/null

    __log "Installing essentials and toolchain"
    __log ">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>"

    # Update package list
    sudo apt-get update

    # install essentials
    sudo apt install -y ca-certificates gpg wget curl zip unzip tar

    # Install toolchain
    apt install -y git build-essential cmake ninja-build  \
      autoconf automake libtool pkg-config

    # Install clang 18
    __log "Adding LLVM PPA"
    __log ">>>>>>>>>>>>>>>"
    CLANG_VERSION=18
    wget https://apt.llvm.org/llvm.sh
    chmod +x llvm.sh
    sudo ./llvm.sh $CLANG_VERSION

    # Install all dependencies
    __log "Installing dependencies"
    __log ">>>>>>>>>>>>>>>>>>>>>>>"

    apt install -y python3-jinja2

    # Dependencies for SDL3
    apt install -y libwayland-dev libxkbcommon-dev libegl1-mesa-dev libibus-1.0-dev libxext-dev

    # Vulkan SDK
    wget -qO- https://packages.lunarg.com/lunarg-signing-key-pub.asc | sudo tee /etc/apt/trusted.gpg.d/lunarg.asc
    sudo wget -qO /etc/apt/sources.list.d/lunarg-vulkan-1.4.304-jammy.list https://packages.lunarg.com/vulkan/1.4.304/lunarg-vulkan-1.4.304-jammy.list
    sudo apt update
    sudo apt install -y vulkan-sdk

    SOURCE_DIR=/vagrant
    VAGRANT_DIR=/home/vagrant
    BUILD_DIR=$VAGRANT_DIR/build
    VCPKG_DIR=$VAGRANT_DIR/vcpkg

    __log "Building the project"
    __log ">>>>>>>>>>>>>>>>>>>>>"

    # Set up vagrant-specific build environment
    rm -rf $BUILD_DIR $VCPKG_DIR

    # Set up vcpkg
    git clone https://github.com/microsoft/vcpkg.git --depth 1 $VCPKG_DIR
    cd $VCPKG_DIR && ./bootstrap-vcpkg.sh

    # Build time
    cd $SOURCE_DIR
    cmake -B $BUILD_DIR -S . --preset=linux-vagrant-debug && \
    cmake --build $BUILD_DIR --target all

    # Run all tests manually
    __log "Running tests"
    __log ">>>>>>>>>>>>"
    cd $BUILD_DIR/test
    for test in t_*; do
      if [[ "$test" != "t_fe_main" ]]; then
        ./$test
      fi
    done

    __log "ALL GOOD. DONE."
    __log ">>>>>>>>>>>>>>"

  SHELL

end

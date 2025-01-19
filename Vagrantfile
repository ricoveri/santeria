Vagrant.configure("2") do |config|
  config.vm.box = "ubuntu/jammy64"
  config.vm.box_version = "20241002.0.0"

  config.vm.provider "virtualbox" do |vb|
    vb.gui = true # Enable GUI
  end

  config.vm.provision "shell", inline: <<-SHELL
    sudo apt-get update

    # install essentials
    sudo apt install -y curl zip unzip tar wget

    # Install toolchain
    apt install -y git build-essential clang cmake ninja-build

    # Install all dependencies
    apt install -y python3-jinja2

    # Dependencies for SDL3
    apt install -y libwayland-dev libxkbcommon-dev libegl1-mesa-dev libibus-1.0-dev libxext-dev

    # Vulkan SDK
    wget -qO- https://packages.lunarg.com/lunarg-signing-key-pub.asc | sudo tee /etc/apt/trusted.gpg.d/lunarg.asc
    sudo wget -qO /etc/apt/sources.list.d/lunarg-vulkan-1.4.304-jammy.list https://packages.lunarg.com/vulkan/1.4.304/lunarg-vulkan-1.4.304-jammy.list
    sudo apt update
    sudo apt install -y vulkan-sdk

    SOURCE_DIR=/vagrant
    VAGRANT_DIR=/vagrant/vagrant
    BUILD_DIR=$VAGRANT_DIR/build
    VCPKG_DIR=$VAGRANT_DIR/vcpkg


    # Set up vagrant-specific build environment
    rm -rf $VAGRANT_DIR

    # Set up vcpkg
    git clone https://github.com/microsoft/vcpkg.git --depth 3 $VCPKG_DIR
    cd $VCPKG_DIR && ./bootstrap-vcpkg.sh

    # Build time
    cd $SOURCE_DIR
    cmake -B $BUILD_DIR -S . --preset=linux-vagrant-debug && \
    cmake --build $BUILD_DIR --target all
  SHELL

end

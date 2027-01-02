FROM gcc:14

WORKDIR "/workspace"

# copy everything into the image
COPY . .

# this is a placeholder until I add Conan for package maagement
# ./install should run this dockerfile and then download models

RUN ./install.sh
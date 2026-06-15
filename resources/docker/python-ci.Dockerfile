FROM python:3.8-slim

LABEL version="1.0"
LABEL description="A Python3.8 image for gitlab ci"

RUN apt-get update && apt-get install -y git git-lfs openssh-client
RUN git lfs install
RUN mkdir -p ~/.ssh
RUN pip install poetry

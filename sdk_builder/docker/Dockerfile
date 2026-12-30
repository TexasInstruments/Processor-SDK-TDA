#  Copyright (C) 2026 Texas Instruments Incorporated - http://www.ti.com/
#
#  Redistribution and use in source and binary forms, with or without
#  modification, are permitted provided that the following conditions
#  are met:
#
#    Redistributions of source code must retain the above copyright
#    notice, this list of conditions and the following disclaimer.
#
#    Redistributions in binary form must reproduce the above copyright
#    notice, this list of conditions and the following disclaimer in the
#    documentation and/or other materials provided with the
#    distribution.
#
#    Neither the name of Texas Instruments Incorporated nor the names of
#    its contributors may be used to endorse or promote products derived
#    from this software without specific prior written permission.
#
#  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
#  "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
#  LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
#  A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
#  OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
#  SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
#  LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
#  DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
#  THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
#  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
#  OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

ARG BASE_IMAGE
FROM ${BASE_IMAGE}

ARG DEBIAN_FRONTEND=noninteractive

ARG USERNAME=edgeai
ARG HOST_UID=1000
ARG HOST_GID=1000

ENV DEBIAN_FRONTEND=noninteractive \
    LANG=C.UTF-8 \
    LC_ALL=C.UTF-8

# Proxy setup, same flow as the edgeai-ti-proxy images. makefile_docker.mak
# stages into the build context:
#   setup_proxy.sh  - copied from scripts/ (sdk_builder)
#   proxy/          - copied from ~/proxy (populated by sourcing
#                     edgeai-ti-proxy/setup_proxy.sh); empty when USE_PROXY=0
# setup_proxy.sh configures apt, wget, curl, git, pip and docker from the
# proxy files when USE_PROXY=1, and clears them otherwise. It runs as root
# here, before any apt or download step.

ARG USE_PROXY=0
ARG HTTP_PROXY
ARG HTTPS_PROXY

ENV USE_PROXY=${USE_PROXY}
ENV http_proxy=${HTTP_PROXY}
ENV https_proxy=${HTTPS_PROXY}

ADD setup_proxy.sh /root/
ADD proxy /root/proxy
RUN /root/setup_proxy.sh

# Tools that setup_psdk_rtos.sh assumes exist before it runs:
#   sudo, ca-certificates  - for sudo apt-get and HTTPS downloads
#   wget                   - used by the script for every TI/ARM/GitHub download
#   curl, jq, unzip        - used by download_components.sh (downloads, JSON
#                            metadata lookup, zip installers)
# The i386 architecture is needed before the script can install libc6:i386
# (ti-cgt-c6000 installer prerequisite), which apt cannot do without it.
RUN dpkg --add-architecture i386 \
 && apt-get update \
 && apt-get install -y --no-install-recommends \ 
 	sudo \
	ca-certificates \ 
	wget \
	curl \
	jq \
	unzip \
 && rm -rf /var/lib/apt/lists/*

# Add a sudo user
RUN addgroup --gid "${HOST_GID}" "${USERNAME}" \
    && adduser --disabled-password --gecos '' \
         --uid "${HOST_UID}" --gid "${HOST_GID}" \
         --shell /bin/bash "${USERNAME}" \
    && usermod -aG sudo "${USERNAME}" \
    && echo '%sudo ALL=(ALL) NOPASSWD:ALL' >> /etc/sudoers \
    && echo 'Defaults env_keep += "DEBIAN_FRONTEND"' >> /etc/sudoers \
    && visudo -cf /etc/sudoers

USER ${USERNAME}
ENV HOME=/home/${USERNAME}
WORKDIR ${HOME}

CMD ["sleep", "infinity"]

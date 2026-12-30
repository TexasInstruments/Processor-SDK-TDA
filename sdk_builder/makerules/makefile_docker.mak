#
# Optional Docker dev environment for the PSDK RTOS SDK.
#
# Nothing in this file runs unless a docker_* target is requested.
#
#   make docker_build   # build the bootstrap image, create the container, and
#                       # run scripts/setup_psdk_rtos.sh inside it
#   make docker_run     # open a shell in the existing container
#   make docker_container_scrub  # remove the container (volume and image kept)
#   make docker_image_scrub      # remove the bootstrap image
#   make docker_scrub_all        # remove the container, then the image
#
# The whole workarea is bind-mounted at the same path inside the container,
# so the workarea root is always the parent of sdk_builder.
#
# Persistence:
#   - Packages installed by setup (apt, pip, npm) live in the container. They
#     survive exiting the shell and docker stop/start, but not container removal.
#   - Tools installed under ~/ti and the rest of $HOME live in a named volume,
#     so they survive container removal.
#

UBUNTU_VER ?= 22.04

DOCKER_IMAGE        ?= $(SOC)-sdk-builder:latest

DIR_HASH := $(shell printf '%s' '$(realpath $(PSDK_PATH))' | sha256sum | cut -c1-12)
DOCKER_CONTAINER    ?= $(SOC)-sdk-builder-$(DIR_HASH)
# Below volume is kept to keep the toolchain installed in the container persistent
DOCKER_TOOLS_VOLUME ?= $(SOC)-sdk-tools-$(DIR_HASH)

# Container user mirrors the host user so files written to the workarea stay
# owned by the host user.
DOCKER_USER      ?= $(shell id -un)
DOCKER_USER_UID  ?= $(shell id -u)
DOCKER_USER_GID  ?= $(shell id -g)

# Docker Hub is blocked on the TI network. The TI Artifactory mirror carries
# the same Ubuntu image. Prepend DOCKER_REPO_INTERNAL to ubuntu docker version
DOCKER_BASE_IMAGE ?= ${DOCKER_REPO_INTERNAL}ubuntu:${UBUNTU_VER}

# Proxy settings are exported by sourcing setup_docker_proxy.sh (TI internal,
# from the psdk_rtos internal_docs tree) before running make. This file reads
# the exported variables only and never decides proxy settings itself. Without
# that script, USE_PROXY is unset and the build runs without proxy settings,
# which is the expected path on the public network.
#
# The Dockerfile runs setup_proxy.sh, which reads the proxy files in ~/proxy
# (created by the same script). Both are staged into a temporary build context
# so the Dockerfile can ADD them.
DOCKER_PROXY_DIR   ?= $(HOME)/proxy

USE_PROXY ?= 0
DOCKER_HTTP_PROXY  := $(or $(http_proxy),$(HTTP_PROXY))
DOCKER_HTTPS_PROXY := $(or $(https_proxy),$(HTTPS_PROXY))
DOCKER_NO_PROXY    := $(or $(no_proxy),$(NO_PROXY))

DOCKER_RUN_ARGS = --init \
		--network host \
		-v $(PSDK_PATH):$(PSDK_PATH) \
		-v $(DOCKER_TOOLS_VOLUME):/home/$(DOCKER_USER) \
		-w $(PSDK_BUILDER_PATH) \
		-e SOC=$(SOC) \
		-e TISDK_IMAGE=$(TISDK_IMAGE) \
		-e VDK=$(VDK) \
		-e http_proxy=${DOCKER_HTTP_PROXY} \
		-e HTTP_PROXY=${DOCKER_HTTP_PROXY} \
		-e https_proxy=${DOCKER_HTTPS_PROXY} \
		-e HTTPS_PROXY=${DOCKER_HTTPS_PROXY} \
		-e no_proxy=${DOCKER_NO_PROXY} \
		-e NO_PROXY=${DOCKER_NO_PROXY}

.PHONY: docker_build docker_run docker_container_scrub docker_image_scrub docker_scrub_all

docker_build:
	@command -v docker >/dev/null 2>&1 || { echo "ERROR: docker is not installed"; exit 1; }
	ctx=$$(mktemp -d) || exit 1; \
	cp $(PSDK_BUILDER_PATH)/docker/* $$ctx/ || { rm -rf $$ctx; exit 1; }; \
	mkdir $$ctx/proxy; \
	if [ "$(USE_PROXY)" = "1" ]; then \
		if [ ! -f "$(DOCKER_PROXY_DIR)/envs.sh" ]; then \
			echo "ERROR: $(DOCKER_PROXY_DIR) not found. Source $(PSDK_PATH)/psdk_rtos/internal_docs/scripts/setup_docker_proxy.sh {dallas/india} first"; \
			rm -rf $$ctx; exit 1; \
		fi; \
		cp -a $(DOCKER_PROXY_DIR)/. $$ctx/proxy/ || { rm -rf $$ctx; exit 1; }; \
	fi; \
	docker build \
		--build-arg BASE_IMAGE=$(DOCKER_BASE_IMAGE) \
		--build-arg USERNAME=$(DOCKER_USER) \
		--build-arg HOST_UID=$(DOCKER_USER_UID) \
		--build-arg HOST_GID=$(DOCKER_USER_GID) \
		--build-arg USE_PROXY=$(USE_PROXY) \
		--build-arg HTTP_PROXY=$(DOCKER_HTTP_PROXY) \
		--build-arg HTTPS_PROXY=$(DOCKER_HTTPS_PROXY) \
		-t $(DOCKER_IMAGE) \
		-f $$ctx/Dockerfile \
		$$ctx; \
	rc=$$?; rm -rf $$ctx; exit $$rc
	-docker rm -f $(DOCKER_CONTAINER) >/dev/null 2>&1
	docker run -d --name $(DOCKER_CONTAINER) $(DOCKER_RUN_ARGS) $(DOCKER_IMAGE) >/dev/null
	if [ "${TI_INTERNAL}" = "1" ] || [ "${TI_INTERNAL}" = "true" ]; then \
	  echo "Running setup_psdk_rtos_internal.sh inside $(DOCKER_CONTAINER) (this can take a long time)"; \
		docker exec -w $(PSDK_PATH) $(DOCKER_CONTAINER) $(PSDK_PATH)/psdk_rtos/internal_docs/scripts/setup_psdk_rtos_auto_ti_internal.sh ${ARGS}; \
	else \
	  echo "Running setup_psdk_rtos.sh inside $(DOCKER_CONTAINER) (this can take a long time)"; \
	  docker exec -w $(PSDK_PATH) $(DOCKER_CONTAINER) $(PSDK_BUILDER_PATH)/scripts/setup_psdk_rtos.sh ${ARGS}; \
	fi;
	docker exec -w $(PSDK_PATH) -e SOC=$(SOC) -e WORKAREA=$(PSDK_PATH) $(DOCKER_CONTAINER) $(PSDK_BUILDER_PATH)/docker/check_setup.sh
	@echo "Container $(DOCKER_CONTAINER) is ready. Open a shell with: make docker_run"

docker_run:
	@state=$$(docker inspect -f '{{.State.Status}}' $(DOCKER_CONTAINER) 2>/dev/null); \
	if [ -z "$$state" ]; then \
		echo "ERROR: container $(DOCKER_CONTAINER) does not exist. Run 'make docker_build' first"; \
		exit 1; \
	fi; \
	if [ "$$state" != "running" ]; then \
		echo "Starting container $(DOCKER_CONTAINER)"; \
		docker start $(DOCKER_CONTAINER) >/dev/null || exit 1; \
	fi; \
	exec docker exec -it -w $(PSDK_BUILDER_PATH) -e SOC=$(SOC) -e TISDK_IMAGE=$(TISDK_IMAGE) -e VDK=$(VDK) $(DOCKER_CONTAINER) bash -l
# Removes the container. The tools volume is kept, so the toolchain under ~/ti
# survives and a later docker_build reuses it.
docker_container_scrub:
	@command -v docker >/dev/null 2>&1 || { echo "ERROR: docker is not installed"; exit 1; }
	@if docker container inspect $(DOCKER_CONTAINER) >/dev/null 2>&1; then \
		docker rm -f $(DOCKER_CONTAINER) >/dev/null && echo "Removed container $(DOCKER_CONTAINER)"; \
	else \
		echo "Container $(DOCKER_CONTAINER) does not exist, nothing to remove"; \
	fi

# Removes the bootstrap image. Fails if a container still uses it, so run
# docker_container_scrub first (docker_scrub_all does this).
docker_image_scrub:
	@command -v docker >/dev/null 2>&1 || { echo "ERROR: docker is not installed"; exit 1; }
	@if docker image inspect $(DOCKER_IMAGE) >/dev/null 2>&1; then \
		docker rmi $(DOCKER_IMAGE) >/dev/null && echo "Removed image $(DOCKER_IMAGE)"; \
	else \
		echo "Image $(DOCKER_IMAGE) does not exist, nothing to remove"; \
	fi

# Sequential on purpose: the container must be gone before the image can be removed.
docker_scrub_all:
	$(MAKE) docker_container_scrub
	$(MAKE) docker_image_scrub

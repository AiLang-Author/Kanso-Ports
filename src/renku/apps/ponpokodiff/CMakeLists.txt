# DirectoryData.cpp is not in the upstream Makefile. It does not
# compile, and nothing else includes it.
kanso_port_program(PonpokoDiff
    EXCLUDE DirectoryData.cpp
)

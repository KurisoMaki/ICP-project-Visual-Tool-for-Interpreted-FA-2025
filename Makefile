BUILD_DIR = build
BIN_DIR = $(BUILD_DIR)
EXECUTABLE = $(BIN_DIR)/ICP
DOC_DIR = doc

TEAM_LEADER_LOGIN = xkucer0v
TEAM_MEMBER_2_LOGIN = xpetra31
TEAM_MEMBER_3_LOGIN = xboudn05

ARCHIVE_NAME = $(TEAM_LEADER_LOGIN)-$(TEAM_MEMBER_2_LOGIN)-$(TEAM_MEMBER_3_LOGIN).zip

# Files and directories to include in the archive
PACK_CONTENT = \
    src \
    examples \
    README.txt \
    Makefile \
    Doxyfile \
	konceptualni_navrh.pdf

.PHONY: all build run clean doxygen pack

# Default target
all: build

# Build the project
build:
	mkdir -p $(BUILD_DIR)
	cd $(BUILD_DIR) && cmake ../src/ICP && cmake --build .

# Run the compiled program
run: build
	$(EXECUTABLE)

# Generate Doxygen documentation
doxygen:
	mkdir -p $(DOC_DIR)
	doxygen Doxyfile

# Clean the build directory and documentation directory
clean:
	rm -rf $(BUILD_DIR)
	rm -rf $(DOC_DIR)
	rm -f $(ARCHIVE_NAME)

# Create the submission archive
pack: clean_pack_first # Optional: clean before packing to ensure no stale archive
	test -f README.txt || (echo "Error: README.txt not found!" && exit 1)
	test -f Makefile || (echo "Error: Makefile not found!" && exit 1)
	test -f Doxyfile || (echo "Error: Doxyfile not found!" && exit 1)

	zip -r $(ARCHIVE_NAME) $(PACK_CONTENT)


# Optional helper target to remove only the archive before repacking
.PHONY: clean_pack_first
clean_pack_first:
	rm -f $(ARCHIVE_NAME)
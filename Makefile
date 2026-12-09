# Makefile for um (Comp 40 Assignment 6)
#
# Includes build rules for um, the Universal Machine emulator,
# and writetests, the unit test generator.
#
# Created: November 25, 2026
# Last modified: November 25, 2026


############## Variables ###############

CC = gcc # The compiler being used

# Updating include path to use Comp 40 .h files and CII interfaces
IFLAGS = -I/comp/40/build/include -I/usr/sup/cii40/include/cii

# Compile flags
# Set debugging information, allow the c99 standard,
# max out warnings, optimize (the UM has a performance goal),
# and use the updated include path
#
CFLAGS = -g -O2 -std=c99 -Wall -Wextra -Werror -Wfatal-errors -pedantic $(IFLAGS)

# Linking flags
# Set debugging information and update linking path
# to include course binaries and CII implementations
LDFLAGS = -g -L/comp/40/build/lib -L/usr/sup/cii40/lib64

# Libraries needed for linking
# -lbitpack is the course-provided Bitpack and MUST come before any other
# linking flags. cii40 is Hanson's binaries (Seq, UArray), -lm for math.
# Add -lum-dis here if you use Um_disassemble for debugging.
LDLIBS = -lbitpack -lcii40-O2 -lm

# Collect all .h files in your directory.
# This way, you can never forget to add
# a local .h file in your dependencies.
INCLUDES = $(shell echo *.h)

############### Rules ###############

all: um writetests


## Compile step (.c files -> .o files)

# To get *any* .o file, compile its .c file with the following rule.
%.o: %.c $(INCLUDES)
	$(CC) $(CFLAGS) -c $< -o $@


## Linking step (.o -> executable program)
um: um.o executor.o segment.o
	$(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)

# Unit test generator: run ./writetests to produce the .um, .0, .1 files
writetests: umlabwrite.o umlab.o
	$(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)

clean:
	rm -f um writetests *.o *.out *.um callgrind.out.*
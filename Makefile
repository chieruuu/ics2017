-include nemu/Makefile.git

default:
	@echo "Please run 'make' under any subprojects to compile."
 
clean:
	-$(MAKE) -C nemu clean
	-$(MAKE) -C nexus-am clean
	-$(MAKE) -C nanos-lite clean
	-$(MAKE) -C navy-apps clean

submit: clean
	git gc
	cd .. && tar cj $(shell basename `pwd`) > $(STU_ID).tar.bz2

count:
	@echo "Total lines (including empty lines):"
	@find . -name "*.[ch]" | xargs wc -l
	@echo "Total lines (excluding empty lines):"
	@find . -name "*.[ch]" | xargs grep -v "^$$" | wc -l

.PHONY: default clean submit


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
	@echo "===== 代码行数统计 ====="
	@echo "1. 总行数（含空行）："
	@find nemu/ -name "*.c" -o -name "*.h" | xargs wc -l | tail -1
	@echo "2. 总行数（不含空行）："
	@find nemu/ -name "*.c" -o -name "*.h" | xargs grep -v '^$$' | wc -l

.PHONY: default clean submit

.PHONY: all demo test report clean

all demo test report clean:
	$(MAKE) --no-print-directory -C coursework $@

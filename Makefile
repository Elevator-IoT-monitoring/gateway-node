.PHONY: build upload monitor clean

build:
	pio run

upload: build
	pio run -t upload

monitor:
	pio device monitor

clean:
	rm -rf .pio
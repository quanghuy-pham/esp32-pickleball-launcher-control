# Launcher control methodology

The v3 controller separates configuration, motion logic, hardware drivers, the command parser and transport links. The DC channels track ramped duty commands. FastAccelStepper generates acceleration-limited step pulses for the TB6600-driven angle axis. The position counter must be reset against a known physical reference and the configured steps per revolution must match the driver switches.

The app uses the same logical commands over serial, BLE and HTTP. It distinguishes real telemetry from simulation and refuses a real shot capture when fresh data is unavailable. The sample record in this release comes from simulation and contains no measured landing distance. The legacy Android implementation uses classic Bluetooth SPP and requires compatible firmware configuration.

The electrical designs are schematic proposals. The project does not demonstrate autonomous targeting, physical launch repeatability, closed-loop DC speed regulation or a manufactured PCB. Physical validation and hardware safety mechanisms remain future work.

#!/bin/bash

echo "Starting Vehicle Core Services..."

# Start sensor service
echo "Starting sensor service..."
sudo systemctl start sensor.service

# Start diagnostic service
echo "Starting diagnostic service..."
sudo systemctl start diagnostic.service

# Start telematic service
echo "Starting telematic service..."
sudo systemctl start telematic.service

echo "All services started!"
echo ""
echo "Check status:"
echo "  systemctl status telematic.service"
echo "  systemctl status diagnostic.service"
echo "  systemctl status sensor.service"
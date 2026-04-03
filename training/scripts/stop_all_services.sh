#!/bin/bash

echo "Stopping Vehicle Core Services..."

sudo systemctl stop telematic.service
sudo systemctl stop diagnostic.service
sudo systemctl stop sensor.service

echo "All services stopped!"
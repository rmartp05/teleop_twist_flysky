# MicroROS FlySky Controller para Husky A200

Este repositorio contiene los paquetes desarrollados para la teleoperación segura y de baja latencia de un robot móvil Husky A200 utilizando una emisora de radiocontrol FlySky. El sistema se basa en un puente de hardware con un microcontrolador ESP32 y el ecosistema nativo de ROS 2 Jazzy mediante micro-ROS.

Desarrollado como Trabajo de Fin de Grado para el grupo de investigación ULE-SLAM-Group.

## Paquetes incluidos

Este repositorio se compone de dos paquetes principales:
* **`flysky_bridge`**: Gestiona la comunicación micro-ROS, procesa la telemetría y muestra la información del estado del robot en tiempo real en la pantalla LCD.
* **`teleop_twist_flysky`**: Paquete principal de ROS 2 que recibe los comandos, los normaliza y los publica hacia el multiplexor (`twist_mux`) con el nivel máximo de prioridad para garantizar la seguridad en la teleoperación.

## Hardware utilizado

  Microcontrolador: ESP32

  Receptor RC: FlySky FS-iA6B (Protocolo IBUS)

  Pantalla local: LCD 20x4 (I2C)

  Plataforma robótica: Husky A200

## Requisitos previos

Para hacer funcionar este proyecto, necesitas el siguiente entorno:
* Sistema Operativo: Ubuntu (versión compatible con Jazzy)
* ROS 2 Jazzy
* Dependencias de terceros requeridas en el espacio de trabajo:
  * `micro-ROS-Agent`
  * `teleop_twist_joy`
  * `twist_mux`

## Instalación y Compilación

1. Ve a la carpeta `src` de tu espacio de trabajo de ROS 2:
   ```bash
   cd ~/tu_workspace/src

2. Clona el repositorio:
   ```bash
   git clone [https://github.com/ULE-SLAM-Group/MicroROS-flysky-controller.git](https://github.com/ULE-SLAM-Group/MicroROS-flysky-controller.git)

3. Compila el espacio de trabajo:
   ```bash
   cd ~/tu_workspace
    colcon build --packages-select flysky_bridge teleop_twist_flysky

   
4. Carga el entorno:
   ```bash
    source install/setup.bash


## Uso

Para iniciar el sistema completo y conectar con el mando FlySky, ejecuta el archivo de lanzamiento maestro:
  ```bash
    ros2 launch teleop_twist_flysky teleop_all.launch.py

```

## Integración en el Husky A200 (Despliegue automático)

Para que el nodo se ejecute automáticamente al encender el robot y el controlador base reconozca la prioridad del mando FlySky sobre la navegación autónoma, es necesario configurar el ecosistema nativo de Clearpath:

### 1. Configuración de prioridades (Twist Mux)
Se ha añadido el FlySky a la jerarquía de prioridades del Husky creando el archivo `/etc/clearpath/platform/config/twist_mux_custom.yaml` con el siguiente contenido:
```yaml
twist_mux:
  ros__parameters:
    topics:
      flysky:
        topic: 'joy_teleop/cmd_vel_flysky'
        timeout: 0.5
        priority: 20

```

### 2. Arranque automático (Systemd)

Se ha creado un servicio para arrancar el entorno de micro-ROS y los nodos de teleoperación al encender el robot. El archivo se ubica en /etc/systemd/system/teleop_twist_flysky.service:

```Ini, TOML
[Unit]
Description=Teleop Flysky Bringup
After=network.target clearpath-platform.service
Requires=clearpath-platform.service

[Service]
User=robot
WorkingDirectory=/home/robot
Environment="ROS_DOMAIN_ID=0"
Environment="RMW_IMPLEMENTATION=rmw_fastrtps_cpp"
ExecStart=/bin/bash -c "source /opt/ros/jazzy/setup.bash && source /home/robot/ros2_ws/install/setup.bash && ros2 launch teleop_twist_flysky teleop_all.launch.py"
StandardOutput=journal
StandardError=journal
Restart=on-failure
RestartSec=5

[Install]
WantedBy=multi-user.target

```

Para habilitarlo:
```bash
sudo systemctl daemon-reload
sudo systemctl enable teleop_twist_flysky.service
sudo systemctl start teleop_twist_flysky.service

```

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




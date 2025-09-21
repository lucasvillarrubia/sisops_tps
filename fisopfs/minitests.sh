#!/bin/bash
set -euo pipefail

FS_BIN=./fisopfs
MNT=./mnt
LOG=fslog
FILEDISK=persistence_file.fisopfs

rm -rf "$MNT" "$LOG" "$FILEDISK"
mkdir -p "$MNT"

stdbuf -oL "$FS_BIN" -f "$MNT" > "$LOG" 2>&1 &
FS_PID=$!

echo "⏳ Esperando a que el FS se monte..."
for i in {1..10}; do
    if grep -q "\[init\] inicializó" "$LOG"; then
        echo "✅ FS montado correctamente"
        break
    fi
    sleep 0.5
done

echo "Salida:"
# Ejecutar operación: mkdir
mkdir "$MNT/testdir"
touch "$MNT/testdir/archivoadentro"
touch "$MNT/archivoenroot"
echo "holaa" > "$MNT/testdir/archivoadentro"
touch "$MNT/testdir/archivoadentro2"
mkdir "$MNT/testdir/subdir"
mkdir "$MNT/otrodir"
cat "$MNT/testdir/archivoadentro"
# rmdir "$MNT/testdir"
mkdir "$MNT/seguro"
rmdir "$MNT/testdir/subdir"
touch "$MNT/seguro/archivo1"
# stat "$MNT/seguro/archivo1"
sleep 5
touch "$MNT/seguro/archivo2"
mkdir "$MNT/seguro/subdir"
echo "contenido" > "$MNT/seguro/archivo1"
echo "contenido2" > "$MNT/seguro/archivo2"
cat "$MNT/seguro/archivo1"
:> "$MNT/seguro/archivo1"
cat "$MNT/seguro/archivo1"
cat "$MNT/seguro/archivo2"
rm "$MNT/seguro/archivo2"
rmdir "$MNT/seguro/subdir"
# stat "$MNT/seguro/archivo1"
rm "$MNT/testdir/archivoadentro2"
mkdir "$MNT/seguro/probando"
touch "$MNT/seguro/probando/archivo1"
echo "probando" > "$MNT/seguro/probando/archivo1"
cat "$MNT/seguro/probando/archivo1"
echo "probando2" > "$MNT/seguro/probando/archivo1"
cat "$MNT/seguro/probando/archivo1"
echo "probando3" >> "$MNT/seguro/probando/archivo1"
cat "$MNT/seguro/probando/archivo1"

# SYMLINKS!
touch "$MNT/seguro/probando/archivo_symlink"
echo "contenido del archivo symlink" > "$MNT/seguro/probando/archivo_symlink"
ln -s "archivo_symlink" "$MNT/seguro/probando/archivo1_link"
cat "$MNT/seguro/probando/archivo1_link"
readlink "$MNT/seguro/probando/archivo1_link"
rm "$MNT/seguro/probando/archivo_symlink"
# El enlace simbólico sigue mostrando el target
readlink "$MNT/seguro/probando/archivo1_link"
rm "$MNT/seguro/probando/archivo1_link"



sleep 5

# echo "===== LOG ====="
# cat "$LOG"
# echo "==============="
echo "============================================================="
echo "CREACIÓN DE DIRECTORIOS"
if grep -q "\[mkdir\] directorio.*/testdir.*creado" "$LOG"; then
    echo "✅ mkdir testdir registrado correctamente"
else
    echo "❌ mkdir testdir NO registrado"
fi
if grep -q "\[mkdir\] directorio.*/seguro/probando.*creado" "$LOG"; then
   echo "✅ subdir 'probando' creado correctamente"
else
   echo "❌ subdir 'probando' NO creado"
fi
if grep -q "\[mkdir\] directorio.*/seguro/subdir.*creado" "$LOG"; then
   echo "✅ subdir 'seguro/subdir' creado correctamente"
else
   echo "❌ subdir 'seguro/subdir' NO creado"
fi
if grep -q "\[mkdir\] directorio.*/otrodir.*creado" "$LOG"; then
    echo "✅ otrodir creado correctamente"
else
    echo "❌ otrodir NO creado"
fi
if grep -q "\[mkdir\] directorio.*/testdir/subdir.*creado" "$LOG"; then
    echo "✅ subdir en testdir creado correctamente"
else
    echo "❌ subdir en testdir NO creado"
fi
echo "============================================================="
echo "CREACIÓN DE ARCHIVOS"
if grep -q "\[create\] archivo.*/archivoenroot.*creado" "$LOG"; then
    echo "✅ archivoenroot creado correctamente"
else
    echo "❌ archivoenroot NO creado"
fi
if grep -q "\[create\] archivo.*/testdir/archivoadentro.*creado" "$LOG"; then
    echo "✅ archivoadentro creado correctamente"
else
    echo "❌ archivoadentro NO creado"
fi
if grep -q "\[create\] archivo.*/seguro/archivo1.*creado" "$LOG"; then
   echo "✅ archivo1 en seguro creado correctamente"
else
   echo "❌ archivo1 en seguro NO creado"
fi
if grep -q "\[create\] archivo.*/seguro/archivo2.*creado" "$LOG"; then
   echo "✅ archivo2 en seguro creado correctamente"
else
   echo "❌ archivo2 en seguro NO creado"
fi
if grep -q "\[create\] archivo.*/seguro/probando/archivo1.*creado" "$LOG"; then
   echo "✅ archivo1 en probando creado correctamente"
else
   echo "❌ archivo1 en probando NO creado"
fi
echo "============================================================="
echo "ESCRITURA DE ARCHIVOS"
if grep -q "\[write\] archivo.*/testdir/archivoadentro.*escrito, offset 0, size 6" "$LOG"; then
    echo "✅ archivoadentro escrito correctamente"
else
    echo "❌ archivoadentro NO escrito"
fi
if grep -q "\[write\] archivo.*/seguro/probando/archivo1.*escrito" "$LOG"; then
   echo "✅ archivo1 en probando escrito correctamente"
else
   echo "❌ archivo1 en probando NO escrito"
fi
echo "============================================================="
echo "LECTURA DE ARCHIVOS"
if grep -q "\[read\] archivo.*/testdir/archivoadentro.*leído" "$LOG"; then
    echo "✅ archivoadentro leído correctamente"
else
    echo "❌ archivoadentro NO leído"
fi
if grep -q "\[read\] archivo.*/seguro/probando/archivo1.*leído" "$LOG"; then
   echo "✅ archivo1 en probando leído correctamente"
else
   echo "❌ archivo1 en probando NO leído"
fi
echo "============================================================="
echo "ELIMINACIÓN DE ARCHIVOS"
if grep -q "\[unlink\] se eliminó /testdir/archivoadentro2" "$LOG"; then
    echo "✅ archivoadentro2 eliminado correctamente"
else
    echo "❌ archivoadentro2 NO eliminado"
fi
if grep -q "\[unlink\] se eliminó /seguro/archivo2" "$LOG"; then
   echo "✅ archivo2 eliminado correctamente"
else
   echo "❌ archivo2 NO eliminado"
fi
echo "============================================================="
echo "ELIMINACIÓN DE DIRECTORIOS"
if grep -q "\[rmdir\] se eliminó el directorio /testdir/subdir" "$LOG"; then
    echo "✅ subdir eliminado correctamente"
else
    echo "❌ subdir NO eliminado"
fi
if grep -q "\[rmdir\] se eliminó el directorio /seguro/subdir" "$LOG"; then
   echo "✅ subdir eliminado correctamente"
else
   echo "❌ subdir NO eliminado"
fi
echo "============================================================="
echo "TRUNCADO DE ARCHIVOS"
if grep -q "\[truncate\] archivo.*/seguro/archivo1.*truncado, nuevo tamaño 0" "$LOG"; then
   echo "✅ archivo1 truncado correctamente"
else
   echo "❌ archivo1 NO truncado"
fi
echo "============================================================="
echo "SYMLINKS"
if grep -q "\[symlink\] enlace simbolico /seguro/probando/archivo1_link creado" "$LOG"; then
    echo "✅ enlace simbólico de archivo creado correctamente"
else
    echo "❌ enlace simbólico de archivo NO creado"
fi
if grep -q "\[readlink\] enlace simbolico /seguro/probando/archivo1_link leído correctamente" "$LOG"; then
    echo "✅ enlace simbólico leído correctamente"
else
    echo "❌ enlace simbólico NO leído"
fi
if grep -q "\[unlink\] se eliminó /seguro/probando/archivo1_link" "$LOG"; then
    echo "✅ enlace simbólico eliminado correctamente"
else
    echo "❌ enlace simbólico NO eliminado"
fi
echo "============================================================="
echo "VERIFICAR QUE NO EXISTA NINGÚN ERROR EN LOG"
if grep -q "\[error\]" "$LOG"; then
    echo "❌ Se encontraron errores en el log"
else
    echo "✅ No se encontraron errores en el log"
fi
echo "============================================================="


umount "$MNT"
wait "$FS_PID"
rmdir "$MNT"
rm "$LOG"
rm "$FILEDISK"
echo "🧹 FS desmontado correctamente"



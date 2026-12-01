package com.tkleisas.nop72

import java.io.BufferedInputStream
import java.io.BufferedOutputStream
import java.io.File
import java.io.IOException
import java.util.zip.ZipEntry
import java.util.zip.ZipInputStream
import java.util.zip.ZipOutputStream

/**
 * Portable NOP-72 project archive: a flat zip of project.json, tapeN.pcm and
 * padN.wav. Import is deliberately strict: top-level names only, a project
 * manifest is required, and the total extracted size is bounded.
 */
object ProjectArchive {
    const val MANIFEST = "project.json"
    const val MAX_FILES = 64
    const val MAX_BYTES = 512L * 1024L * 1024L

    fun write(source: File, output: File) {
        require(source.isDirectory) { "project directory missing" }
        ZipOutputStream(BufferedOutputStream(output.outputStream())).use { zip ->
            val files = source.listFiles()
                ?.filter { it.isFile }
                ?.sortedBy { it.name }
                ?: emptyList()
            for (file in files) {
                val entry = ZipEntry(file.name)
                zip.putNextEntry(entry)
                file.inputStream().use { it.copyTo(zip) }
                zip.closeEntry()
            }
        }
    }

    fun extract(archive: File, destination: File) {
        val root = destination.canonicalFile
        destination.deleteRecursively()
        if (!destination.mkdirs()) throw IOException("cannot create staging")
        var files = 0
        var total = 0L
        var hasManifest = false

        ZipInputStream(BufferedInputStream(archive.inputStream())).use { zip ->
            while (true) {
                val entry = zip.nextEntry ?: break
                if (entry.isDirectory) {
                    zip.closeEntry()
                    continue
                }
                val name = entry.name
                if (name.isEmpty() || name.contains('/') || name.contains('\\') ||
                    name == "." || name == "..") {
                    throw IOException("unsafe archive entry")
                }
                if (++files > MAX_FILES) throw IOException("too many files")
                val out = File(root, name)
                if (out.parentFile?.canonicalFile != root) {
                    throw IOException("archive escapes destination")
                }
                out.outputStream().use { output ->
                    val buffer = ByteArray(64 * 1024)
                    while (true) {
                        val read = zip.read(buffer)
                        if (read < 0) break
                        total += read
                        if (total > MAX_BYTES) throw IOException("archive too large")
                        output.write(buffer, 0, read)
                    }
                }
                zip.closeEntry()
                if (name == MANIFEST) hasManifest = true
            }
        }
        if (!hasManifest) {
            destination.deleteRecursively()
            throw IOException("not a NOP-72 project")
        }
    }
}

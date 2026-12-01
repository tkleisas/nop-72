package com.tkleisas.nop72

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File
import java.io.IOException
import java.nio.file.Files
import java.util.zip.ZipEntry
import java.util.zip.ZipOutputStream

class ProjectArchiveTest {
    @Test
    fun roundTripCopiesTheProject() {
        val root = Files.createTempDirectory("nop-archive").toFile()
        val source = File(root, "project").apply { mkdirs() }
        File(source, "project.json").writeText("{\"version\":1}")
        val pcm = ByteArray(4096) { (it % 251).toByte() }
        File(source, "tape1.pcm").writeBytes(pcm)
        val zip = File(root, "project.zip")

        ProjectArchive.write(source, zip)
        val dest = File(root, "restored")
        ProjectArchive.extract(zip, dest)

        assertEquals("{\"version\":1}", File(dest, "project.json").readText())
        assertArrayEquals(pcm, File(dest, "tape1.pcm").readBytes())
        assertTrue(zip.length() > 0)
    }

    @Test(expected = IOException::class)
    fun rejectsPathTraversal() {
        val root = Files.createTempDirectory("nop-archive-bad").toFile()
        val zip = File(root, "bad.zip")
        ZipOutputStream(zip.outputStream()).use { out ->
            out.putNextEntry(ZipEntry("../evil.txt"))
            out.write("no".toByteArray())
            out.closeEntry()
        }
        ProjectArchive.extract(zip, File(root, "dest"))
    }

    @Test
    fun rejectsMissingManifest() {
        val root = Files.createTempDirectory("nop-archive-empty").toFile()
        val zip = File(root, "empty.zip")
        ZipOutputStream(zip.outputStream()).use { out ->
            out.putNextEntry(ZipEntry("tape1.pcm"))
            out.write(ByteArray(16))
            out.closeEntry()
        }
        var failed = false
        try {
            ProjectArchive.extract(zip, File(root, "dest"))
        } catch (expected: IOException) {
            failed = true
        }
        assertTrue(failed)
        assertFalse(File(File(root, "dest"), "tape1.pcm").exists())
    }

    @Test(expected = IOException::class)
    fun rejectsNestedDirectories() {
        val root = Files.createTempDirectory("nop-archive-nested").toFile()
        val zip = File(root, "nested.zip")
        ZipOutputStream(zip.outputStream()).use { out ->
            out.putNextEntry(ZipEntry("samples/pad1.wav"))
            out.write(ByteArray(8))
            out.closeEntry()
        }
        ProjectArchive.extract(zip, File(root, "dest"))
    }
}
